// Copyright 2021-2025 ETH Zurich and University of Bologna.
// Solderpad Hardware License, Version 0.51, see LICENSE for details.
// SPDX-License-Identifier: SHL-0.51
//
// Author: Matheus Cavalcante <matheusd@iis.ee.ethz.ch>
// Description:
// This is Ara's vector load/store unit. It is used exclusively for vector
// loads and vector stores. There are no guarantees regarding concurrency
// and coherence with Ariane's own load/store unit.

module vlsu import ara_pkg::*; import rvv_pkg::*; #(
    parameter  int  unsigned NrLanes = 0,
    parameter  type          vaddr_t = logic,  // Type used to address vector register file elements
    // AXI Interface parameters
    parameter  int  unsigned AxiDataWidth = 0,
    parameter  int  unsigned AxiAddrWidth = 0,
    parameter  type          axi_ar_t     = logic,
    parameter  type          axi_r_t      = logic,
    parameter  type          axi_aw_t     = logic,
    parameter  type          axi_w_t      = logic,
    parameter  type          axi_b_t      = logic,
    parameter  type          axi_req_t    = logic,
    parameter  type          axi_resp_t   = logic,
    // Dependant parameters. DO NOT CHANGE!
    localparam int  unsigned DataWidth    = $bits(elen_t),
    localparam type          strb_t       = logic [DataWidth/8-1:0]
  ) (
    input  logic                    clk_i,
    input  logic                    rst_ni,
    // Id
    input  id_cluster_t             cluster_id_i,
    input  num_cluster_t            num_clusters_i,
    // AXI Memory Interface
    output axi_req_t                axi_req_o,
    input  axi_resp_t               axi_resp_i,
    output cluster_metadata_t       cluster_metadata_o,
    // Synchronization for indexed operations
    output logic                    idx_completed_o,
    input  logic                    idx_completed_sync_i,
    // Interface with the dispatcher
    input  logic                    core_st_pending_i,
    output logic                    load_complete_o,
    output logic                    store_complete_o,
    output logic                    rs_complete_o,
    output logic                    store_pending_o,
    // Interface with the sequencer
    input  pe_req_t                 pe_req_i,
    input  logic                    pe_req_valid_i,
    input  logic      [NrVInsn-1:0] pe_vinsn_running_i,
    output logic      [1:0]         pe_req_ready_o,         // Load (0) and Store (1) units
    output pe_resp_t  [1:0]         pe_resp_o,              // Load (0) and Store (1) units
    output logic                    addrgen_ack_o,
    output logic                    addrgen_error_o,
    output vlen_t                   addrgen_error_vl_o,
    // Interface with the lanes
    // Store unit operands
    input  elen_t     [NrLanes-1:0] stu_operand_i,
    input  logic      [NrLanes-1:0] stu_operand_valid_i,
    output logic      [NrLanes-1:0] stu_operand_ready_o,
    // Address generation operands
    input  elen_t     [NrLanes-1:0] addrgen_operand_i,
    input  target_fu_e[NrLanes-1:0] addrgen_operand_target_fu_i,
    input  logic      [NrLanes-1:0] addrgen_operand_valid_i,
    output logic                    addrgen_operand_ready_o,
    // Interface with the Mask unit
    input  strb_t     [NrLanes-1:0] mask_i,
    input  logic      [NrLanes-1:0] mask_valid_i,
    output logic                    vldu_mask_ready_o,
    output logic                    vstu_mask_ready_o,
    // Results
    output logic      [NrLanes-1:0] ldu_result_req_o,
    output vid_t      [NrLanes-1:0] ldu_result_id_o,
    output vaddr_t    [NrLanes-1:0] ldu_result_addr_o,
    output elen_t     [NrLanes-1:0] ldu_result_wdata_o,
    output strb_t     [NrLanes-1:0] ldu_result_be_o,
    input  logic      [NrLanes-1:0] ldu_result_gnt_i,
    input  logic      [NrLanes-1:0] ldu_result_final_gnt_i
  );

  ///////////////////
  //  Definitions  //
  ///////////////////

  typedef logic [AxiAddrWidth-1:0] axi_addr_t;

  ///////////////
  //  AXI Cut  //
  ///////////////

  // Internal AXI request signals
  axi_req_t  axi_req;
  axi_resp_t axi_resp;

  axi_cut #(
    .ar_chan_t (axi_ar_t  ),
    .r_chan_t  (axi_r_t   ),
    .aw_chan_t (axi_aw_t  ),
    .w_chan_t  (axi_w_t   ),
    .b_chan_t  (axi_b_t   ),
    .axi_req_t (axi_req_t ),
    .axi_resp_t(axi_resp_t)
  ) i_axi_cut (
    .clk_i     (clk_i     ),
    .rst_ni    (rst_ni    ),
    .mst_req_o (axi_req_o ),
    .mst_resp_i(axi_resp_i),
    .slv_req_i (axi_req   ),
    .slv_resp_o(axi_resp  )
  );

  `include "common_cells/registers.svh" 

  

  // cluster_metadata_t cluster_metadata;
  // `FF(cluster_metadata_o, cluster_metadata, cluster_metadata_t'('0), clk_i, rst_ni);

  logic idx_completed;
  logic idx_completed_sync;
  `FF(idx_completed_o, idx_completed, 1'b0, clk_i, rst_ni);
  `FF(idx_completed_sync, idx_completed_sync_i, 1'b0, clk_i, rst_ni);

  ///////////////////////////////
  //  RESHUFFLE REQ SPLITTING  //
  ///////////////////////////////

  // Determines if we are in reshuffle load or store
  logic rs_phase;
  // Effective request to PEs
  pe_req_t pe_req_eff;
  // Gated ready signal from PEs to sequencer
  logic [1:0] pe_req_ready_d;
  // reshuffle load completion
  logic rs_ld_complete_d, rs_ld_complete_q;
  // Effective valid signal to PEs
  logic pe_req_valid_eff;

  // Gate response
  pe_resp_t [1:0] pe_resp_d;
  // Gate addrgen acks
  logic addrgen_ack_d;

  // Smallest possible granularity for reshuffle
  localparam int unsigned ChunksPerReg = VLENB / NrLanes / 8;
  rvv_pkg::vtype_t rs_vtype_ld;
  vew_e  rs_sew;
  vlen_t rs_vl;
  vlen_t rs_vstart;

  logic rs_next_is_st; // if next op is a store
  logic rs_issued_last_q; // Issuing back to back messes with addrgen
  logic [NrVInsn-1:0] pe_vinsn_running_eff_d, pe_vinsn_running_eff_q; // gate op tracker

  // Counters
  logic [$clog2(ChunksPerReg + 1)-1:0] rs_st_cnt_q, rs_st_cnt_d; // stores completed for this register
  logic [$clog2(ChunksPerReg + 1)-1:0] rs_ld_cnt_q, rs_ld_cnt_d; // loads completed
  logic [$clog2(ChunksPerReg + 1)-1:0] rs_st_issued_cnt_q, rs_st_issued_cnt_d; // stores issued for this register
  logic [$clog2(ChunksPerReg + 1)-1:0] rs_ld_issued_cnt_q, rs_ld_issued_cnt_d; // loads issued
  logic [$clog2(ChunksPerReg + 1):0]   rs_ack_cnt_q, rs_ack_cnt_d; // addrgen acks seen (reshuffle only)
  logic [$clog2(ChunksPerReg + 1):0] rs_chunk; // current chunk being processed

  assign rs_next_is_st = (rs_st_issued_cnt_q < ChunksPerReg) && (rs_st_issued_cnt_q <= rs_ld_issued_cnt_q);
  assign rs_phase      = !rs_next_is_st;
  assign rs_chunk = rs_next_is_st ? rs_st_issued_cnt_q : rs_ld_issued_cnt_q;
  assign rs_sew    = rs_phase ? rs_vtype_ld.vsew : pe_req_i.vtype.vsew;
  assign rs_vstart = vlen_t'(rs_chunk) * ((8*NrLanes) >> rs_sew);
  assign rs_vl     = (vlen_t'(rs_chunk) + 1) * ((8*NrLanes) >> rs_sew);

  logic rs_active_q;
  logic rs_last_ld_done;
  assign rs_last_ld_done = rs_ld_complete_d && (rs_ld_cnt_q == ChunksPerReg-1);

  always_ff @(posedge clk_i or negedge rst_ni) begin
    if (!rst_ni)                                           rs_active_q <= 1'b0;
    else if (rs_last_ld_done)                              rs_active_q <= 1'b0;
    else if (pe_req_valid_eff && pe_req_i.is_reshuffle)    rs_active_q <= 1'b1;
  end

  cluster_metadata_t cluster_metadata, cluster_metadata_ff;
  always_comb begin
    cluster_metadata_ff              = cluster_metadata;
    cluster_metadata_ff.is_reshuffle = rs_active_q;   // overrides the addrgen's value
  end
  `FF(cluster_metadata_o, cluster_metadata_ff, cluster_metadata_t'('0), clk_i, rst_ni);
 
  always_ff @(posedge clk_i or negedge rst_ni) begin: vlsu_counters
    if (!rst_ni) begin
      rs_st_cnt_q            <= '0;
      rs_ld_cnt_q            <= '0;
      rs_ack_cnt_q           <= '0;
      rs_ld_issued_cnt_q     <= '0;
      rs_st_issued_cnt_q     <= '0;
      rs_ld_complete_q       <= 1'b0;
      rs_issued_last_q       <= '0;
      pe_vinsn_running_eff_q <= '0;

    end else begin
      rs_st_cnt_q            <= rs_st_cnt_d;
      rs_ld_cnt_q            <= rs_ld_cnt_d;
      rs_ack_cnt_q           <= rs_ack_cnt_d;
      rs_ld_complete_q       <= rs_ld_complete_d;
      rs_ld_issued_cnt_q     <= rs_ld_issued_cnt_d;
      rs_st_issued_cnt_q     <= rs_st_issued_cnt_d;
      pe_vinsn_running_eff_q <= pe_vinsn_running_eff_d;
      rs_issued_last_q       <= pe_req_valid_eff && pe_req_i.is_reshuffle;
    end
  end

  // Request gating
  always_comb begin
    if (pe_req_i.is_reshuffle) begin
      if (!rs_phase) begin
        // Store
        pe_req_eff = '{
                id            : pe_req_i.id,
                op            : VSE,
                vm            : pe_req_i.vm,
                eew_vmask     : pe_req_i.eew_vmask,
                vfu           : VFU_StoreUnit,
                vs1           : pe_req_i.vs1,
                use_vs1       : pe_req_i.use_vs1,
                conversion_vs1: pe_req_i.conversion_vs1,
                eew_vs1       : pe_req_i.eew_vs1,
                vs2           : pe_req_i.vs2,
                use_vs2       : pe_req_i.use_vs2,
                conversion_vs2: pe_req_i.conversion_vs2,
                eew_vs2       : pe_req_i.eew_vs2,
                use_vd_op     : pe_req_i.use_vd_op,
                eew_vd_op     : pe_req_i.eew_vd_op,
                scalar_op     : pe_req_i.scalar_op,
                use_scalar_op : pe_req_i.use_scalar_op,
                swap_vs2_vd_op: pe_req_i.swap_vs2_vd_op,
                stride        : pe_req_i.stride,
                is_stride_np2 : pe_req_i.is_stride_np2,
                vd            : pe_req_i.vd,
                use_vd        : pe_req_i.use_vd,
                emul          : pe_req_i.emul,
                fp_rm         : pe_req_i.fp_rm,
                wide_fp_imm   : pe_req_i.wide_fp_imm,
                cvt_resize    : pe_req_i.cvt_resize,
                scale_vl      : pe_req_i.scale_vl,
                vl            : rs_vl,
                vl_cluster    : (rs_vl - rs_vstart) << num_clusters_i,
                use_eew1      : pe_req_i.use_eew1,
                vstart        : rs_vstart,
                vtype         : pe_req_i.vtype,
                is_reshuffle  : pe_req_i.is_reshuffle,
                rs_ld_last    : 1'b0,
                hazard_vd     : pe_req_i.hazard_vd,
                hazard_vm     : pe_req_i.hazard_vm,
                hazard_vs1    : pe_req_i.hazard_vs1,
                hazard_vs2    : pe_req_i.hazard_vs2,
                default       : '0
              };
      end else begin
        // Load
        pe_req_eff = '{
                id            : pe_req_i.id,
                op            : VLE,
                vm            : pe_req_i.vm,
                eew_vmask     : pe_req_i.eew_vmask,
                vfu           : VFU_LoadUnit,
                vs1           : pe_req_i.vs1,
                use_vs1       : 1'b0,
                conversion_vs1: pe_req_i.conversion_vs1,
                eew_vs1       : pe_req_i.eew_vs1,
                vs2           : pe_req_i.vs2,
                use_vs2       : pe_req_i.use_vs2,
                conversion_vs2: pe_req_i.conversion_vs2,
                eew_vs2       : pe_req_i.eew_vs2,
                use_vd_op     : pe_req_i.use_vd_op,
                eew_vd_op     : pe_req_i.eew_vd_op,
                scalar_op     : pe_req_i.scalar_op,
                use_scalar_op : pe_req_i.use_scalar_op,
                swap_vs2_vd_op: pe_req_i.swap_vs2_vd_op,
                stride        : pe_req_i.stride,
                is_stride_np2 : pe_req_i.is_stride_np2,
                vd            : pe_req_i.vd,
                use_vd        : 1'b1,
                emul          : pe_req_i.emul,
                fp_rm         : pe_req_i.fp_rm,
                wide_fp_imm   : pe_req_i.wide_fp_imm,
                cvt_resize    : pe_req_i.cvt_resize,
                scale_vl      : pe_req_i.scale_vl,
                vl            : rs_vl,
                vl_cluster    : (rs_vl - rs_vstart) << num_clusters_i,
                use_eew1      : 1'b0,
                vstart        : rs_vstart,
                vtype         : rs_vtype_ld,
                is_reshuffle  : pe_req_i.is_reshuffle,
                rs_ld_last    : (rs_ld_issued_cnt_q == ChunksPerReg - 1),
                hazard_vd     : pe_req_i.hazard_vd,
                hazard_vm     : pe_req_i.hazard_vm,
                hazard_vs1    : pe_req_i.hazard_vs1,
                hazard_vs2    : pe_req_i.hazard_vs2,
                default       : '0
              };
      end
    end else begin
      // Normal case : feedforeward
      pe_req_eff = pe_req_i;
    end
  end

  // Issue reshuffle ops and manage signals
  always_comb begin
    // Default
    rs_st_cnt_d          = rs_st_cnt_q;
    rs_ld_cnt_d          = rs_ld_cnt_q;
    rs_ack_cnt_d         = rs_ack_cnt_q;
    rs_ld_issued_cnt_d   = rs_ld_issued_cnt_q;
    rs_st_issued_cnt_d   = rs_st_issued_cnt_q;

    rs_vtype_ld      = pe_req_i.vtype;
    rs_vtype_ld.vsew = pe_req_i.eew_vs2;

    rs_complete_o  = 1'b0;
    addrgen_ack_o  = 1'b0;
    pe_req_ready_o = pe_req_ready_d;

    if (rs_ld_complete_d) begin
        rs_ld_cnt_d = rs_ld_cnt_q + 1;
    end

    // After last st completes, resent counters + rs complete signal
    if (rs_ld_cnt_d == ChunksPerReg) begin
      rs_complete_o        = 1'b1;
      rs_st_issued_cnt_d   = '0;
      rs_ld_issued_cnt_d   = '0;
      rs_st_cnt_d          = '0;
      rs_ld_cnt_d          = '0;
    end

    pe_vinsn_running_eff_d = pe_vinsn_running_eff_q;
    pe_resp_o = pe_resp_d;

    // Gate completion of rs ops but let normal through
    if (rs_ld_complete_q) begin
      pe_resp_o[OffsetLoad].vinsn_done = '0;
    end

    if (pe_req_i.is_reshuffle) begin
      // Gate signals to sequencer
      pe_req_valid_eff='0;
      pe_vinsn_running_eff_d &= ~pe_resp_d[0].vinsn_done;
      pe_vinsn_running_eff_d &= ~pe_resp_d[1].vinsn_done;
      pe_vinsn_running_eff_d[pe_req_i.id] = 1'b0;
      pe_resp_o[OffsetLoad ].vinsn_done[pe_req_i.id] = 1'b0;
      pe_resp_o[OffsetStore].vinsn_done[pe_req_i.id] = 1'b0;
      rs_complete_o = 1'b0;

      if (store_complete_o) begin
        rs_st_cnt_d = rs_st_cnt_q + 1;
      end

      if (addrgen_ack_d) begin
        rs_ack_cnt_d = rs_ack_cnt_q + 1;
      end

      // Issue reshuffle loads and stores
      if (!rs_phase) begin
        // Store
        if (rs_st_issued_cnt_q < ChunksPerReg && pe_req_ready_d[OffsetStore] && !rs_issued_last_q) begin
          rs_st_issued_cnt_d = rs_st_issued_cnt_q + 1;
          pe_req_valid_eff   = 1'b1;
        end
      end else begin
        // Load
        if (rs_ld_issued_cnt_q < ChunksPerReg && rs_ld_issued_cnt_q < rs_st_issued_cnt_q
            && pe_req_ready_d[OffsetLoad] && !rs_issued_last_q) begin
          rs_ld_issued_cnt_d = rs_ld_issued_cnt_q + 1;
          pe_req_valid_eff   = 1'b1;
        end
      end

      // When all the acks have been recieved, send ack & completion to sequencer
      if (rs_ack_cnt_q == 2*(ChunksPerReg) && rs_st_cnt_q == ChunksPerReg) begin
        rs_ack_cnt_d='0;
        addrgen_ack_o = 1'b1;
        pe_resp_o[OffsetStore].vinsn_done[pe_req_i.id] = 1'b1;
      end

    end else begin
      // Normal op
      addrgen_ack_o = addrgen_ack_d;
      pe_req_valid_eff = pe_req_valid_i;
      pe_vinsn_running_eff_d = pe_vinsn_running_i;
    end
  end

  //////////////////////////
  //  Address Generation  //
  //////////////////////////

  // Interface with the load/store units
  addrgen_axi_req_t axi_addrgen_req;
  logic             axi_addrgen_req_valid;
  logic             ldu_axi_addrgen_req_ready;
  logic             stu_axi_addrgen_req_ready;

  addrgen_axi_req_t ldu_axi_addrgen_req, stu_axi_addrgen_req;
  logic             ldu_axi_addrgen_req_valid, stu_axi_addrgen_req_valid;

    addrgen #(
    .NrLanes     (NrLanes     ),
    .AxiDataWidth(AxiDataWidth),
    .AxiAddrWidth(AxiAddrWidth),
    .axi_ar_t    (axi_ar_t    ),
    .axi_aw_t    (axi_aw_t    )
  ) i_addrgen (
    .clk_i                      (clk_i                      ),
    .rst_ni                     (rst_ni                     ),
    // Id
    .cluster_id_i               (cluster_id_i               ),
    .num_clusters_i             (num_clusters_i             ),
    // AXI Memory Interface
    .axi_aw_o                   (axi_req.aw                 ),
    .axi_aw_valid_o             (axi_req.aw_valid           ),
    .axi_aw_ready_i             (axi_resp.aw_ready          ),
    .axi_ar_o                   (axi_req.ar                 ),
    .axi_ar_valid_o             (axi_req.ar_valid           ),
    .axi_ar_ready_i             (axi_resp.ar_ready          ),
    .cluster_metadata_o         (cluster_metadata           ),
    .idx_completed_o            (idx_completed              ),
    .idx_completed_sync_i       (idx_completed_sync         ),
    // Interface with dispatcher
    .core_st_pending_i          (core_st_pending_i          ),
    // Interface with the sequencer
    .pe_req_i                   (pe_req_eff                 ),
    .pe_req_valid_i             (pe_req_valid_eff             ),
    .pe_vinsn_running_i         (pe_vinsn_running_eff_d         ),
    .addrgen_ack_o              (addrgen_ack_d              ),
    .addrgen_error_o            (addrgen_error_o            ),
    .addrgen_error_vl_o         (addrgen_error_vl_o         ),
    // Interface with the lanes
    .addrgen_operand_i          (addrgen_operand_i          ),
    .addrgen_operand_target_fu_i(addrgen_operand_target_fu_i),
    .addrgen_operand_valid_i    (addrgen_operand_valid_i    ),
    .addrgen_operand_ready_o    (addrgen_operand_ready_o    ),
    // Interface with the load/store units
    .ldu_axi_addrgen_req_o      (ldu_axi_addrgen_req       ),
    .ldu_axi_addrgen_req_valid_o(ldu_axi_addrgen_req_valid ),
    .ldu_axi_addrgen_req_ready_i(ldu_axi_addrgen_req_ready ),
    .stu_axi_addrgen_req_o      (stu_axi_addrgen_req       ),
    .stu_axi_addrgen_req_valid_o(stu_axi_addrgen_req_valid ),
    .stu_axi_addrgen_req_ready_i(stu_axi_addrgen_req_ready )

  );

  ////////////////////////
  //  Vector Load Unit  //
  ////////////////////////

  vldu #(
    .AxiAddrWidth(AxiAddrWidth),
    .AxiDataWidth(AxiDataWidth),
    .axi_r_t     (axi_r_t     ),
    .NrLanes     (NrLanes     ),
    .vaddr_t     (vaddr_t     )
  ) i_vldu (
    .clk_i                  (clk_i                     ),
    .rst_ni                 (rst_ni                    ),
    .cluster_id_i           (cluster_id_i              ),
    // AXI Memory Interface
    .axi_r_i                (axi_resp.r                ),
    .axi_r_valid_i          (axi_resp.r_valid          ),
    .axi_r_ready_o          (axi_req.r_ready           ),
    // Interface with the dispatcher
    .load_complete_o        (load_complete_o           ),
    .rs_ld_complete_o          (rs_ld_complete_d        ),
    // Interface with the main sequencer
    .pe_req_i               (pe_req_eff                  ),
    .pe_req_valid_i         (pe_req_valid_eff  ),
    .pe_vinsn_running_i     (pe_vinsn_running_eff_d        ),
    .pe_req_ready_o         (pe_req_ready_d[OffsetLoad]),
    .pe_resp_o              (pe_resp_d[OffsetLoad]     ),
    // Interface with the address generator
    .axi_addrgen_req_i      (ldu_axi_addrgen_req      ),
    .axi_addrgen_req_valid_i(ldu_axi_addrgen_req_valid),
    .axi_addrgen_req_ready_o(ldu_axi_addrgen_req_ready ),
    // Interface with the Mask unit
    .mask_i                 (mask_i                    ),
    .mask_valid_i           (mask_valid_i              ),
    .mask_ready_o           (vldu_mask_ready_o         ),
    // Interface with the lanes
    .ldu_result_req_o       (ldu_result_req_o          ),
    .ldu_result_addr_o      (ldu_result_addr_o         ),
    .ldu_result_id_o        (ldu_result_id_o           ),
    .ldu_result_wdata_o     (ldu_result_wdata_o        ),
    .ldu_result_be_o        (ldu_result_be_o           ),
    .ldu_result_gnt_i       (ldu_result_gnt_i          ),
    .ldu_result_final_gnt_i (ldu_result_final_gnt_i    )
  );

  /////////////////////////
  //  Vector Store Unit  //
  /////////////////////////

  vstu #(
    .AxiAddrWidth(AxiAddrWidth),
    .AxiDataWidth(AxiDataWidth),
    .axi_w_t     (axi_w_t     ),
    .axi_b_t     (axi_b_t     ),
    .NrLanes     (NrLanes     ),
    .vaddr_t     (vaddr_t     )
  ) i_vstu (
    .clk_i                  (clk_i                      ),
    .rst_ni                 (rst_ni                     ),
    .cluster_id_i           (cluster_id_i               ),
    // AXI Memory Interface
    .axi_w_o                (axi_req.w                  ),
    .axi_w_valid_o          (axi_req.w_valid            ),
    .axi_w_ready_i          (axi_resp.w_ready           ),
    .axi_b_i                (axi_resp.b                 ),
    .axi_b_valid_i          (axi_resp.b_valid           ),
    .axi_b_ready_o          (axi_req.b_ready            ),
    // Interface with the dispatcher
    .store_pending_o        (store_pending_o            ),
    .store_complete_o       (store_complete_o           ),
    // Interface with the main sequencer
    .pe_req_i               (pe_req_eff                   ),
    .pe_req_valid_i         (pe_req_valid_eff ),
    .pe_vinsn_running_i     (pe_vinsn_running_eff_d         ),
    .pe_req_ready_o         (pe_req_ready_d[OffsetStore]),
    .pe_resp_o              (pe_resp_d[OffsetStore]     ),
    // Interface with the address generator
    .axi_addrgen_req_i      (stu_axi_addrgen_req      ),
    .axi_addrgen_req_valid_i(stu_axi_addrgen_req_valid),
    .axi_addrgen_req_ready_o(stu_axi_addrgen_req_ready  ),
    // Interface with the Mask unit
    .mask_i                 (mask_i                     ),
    .mask_valid_i           (mask_valid_i               ),
    .mask_ready_o           (vstu_mask_ready_o          ),
    // Interface with the lanes
    .stu_operand_i          (stu_operand_i              ),
    .stu_operand_valid_i    (stu_operand_valid_i        ),
    .stu_operand_ready_o    (stu_operand_ready_o        )
  );

  //////////////////
  //  Assertions  //
  //////////////////

  if (AxiDataWidth == 0)
    $error("[vlsu] The data width of the AXI bus cannot be zero.");

  if (AxiAddrWidth == 0)
    $error("[vlsu] The address width of the AXI bus cannot be zero.");

  if (NrLanes == 0)
    $error("[vlsu] Ara needs to have at least one lane.");

  // `ifndef SYNTHESIS
  //   int unsigned rs_total_cnt = 0;
  //   always_ff @(posedge clk_i) if (rst_ni && cluster_id_i == 0 && pe_req_i.is_reshuffle && addrgen_ack_o) begin
  //     rs_total_cnt <= rs_total_cnt + 1;
  //     $display("[RS-TOTAL] reshuffle #%0d done @ %0t", rs_total_cnt + 1, $time);
  //   end
  //   final $display("[RS-TOTAL] total reshuffles: %0d", rs_total_cnt);
  // `endif

  //   int unsigned dbg_v_idle;
  // always_ff @(posedge clk_i) if (rst_ni && cluster_id_i == 0 && pe_req_i.is_reshuffle) begin
  //   if (pe_req_valid_eff) $display("[RSV %0t] issue %s st=%0d ld=%0d", $time, rs_phase ? "LD" : "ST",
  //                                  rs_st_issued_cnt_q, rs_ld_issued_cnt_q);
  //   dbg_v_idle <= pe_req_valid_eff ? 0 : dbg_v_idle + 1;
  //   if (dbg_v_idle == 300)
  //     $display("[RSV %0t] STALL st_iss=%0d ld_iss=%0d st_cnt=%0d ld_cnt=%0d ack=%0d ready=%b last=%b",
  //              $time, rs_st_issued_cnt_q, rs_ld_issued_cnt_q, rs_st_cnt_q, rs_ld_cnt_q,
  //              rs_ack_cnt_q, pe_req_ready_d, rs_issued_last_q);

//   `ifndef SYNTHESIS
//   int unsigned dbg_v_idle;
//   always_ff @(posedge clk_i) if (rst_ni && pe_req_i.is_reshuffle) begin
//     dbg_v_idle <= pe_req_valid_eff ? 0 : dbg_v_idle + 1;
//     if (dbg_v_idle == 100)
//       $display("[RSV %0t] cl=%0d STALL st_iss=%0d ld_iss=%0d st_cnt=%0d ld_cnt=%0d ack=%0d ready=%b last=%b",
//                $time, cluster_id_i, rs_st_issued_cnt_q, rs_ld_issued_cnt_q, rs_st_cnt_q,
//                rs_ld_cnt_q, rs_ack_cnt_q, pe_req_ready_d, rs_issued_last_q);
//   end
// `endif
  // end

  `ifndef SYNTHESIS
  int unsigned dbg_v;
  always @(posedge clk_i) begin
    if (!rst_ni || !pe_req_i.is_reshuffle || pe_req_valid_eff) dbg_v <= 0;
    else dbg_v <= dbg_v + 1;
    if (dbg_v == 5000)
      $display("[VLSU %0t] cl=%0d STUCK vs1=v%0d issued st=%0d ld=%0d done st=%0d ld=%0d ack=%0d ready=%b operands=%b",
        $time, cluster_id_i, pe_req_i.vs1, rs_st_issued_cnt_q, rs_ld_issued_cnt_q,
        rs_st_cnt_q, rs_ld_cnt_q, rs_ack_cnt_q, pe_req_ready_d, stu_operand_valid_i);
  end
`endif

endmodule : vlsu

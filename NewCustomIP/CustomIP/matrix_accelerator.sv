//Naive accelerator in softcore processor

// module matrix_accelerator (
//     input  logic        clk,
//     input  logic        reset,

//     // Avalon-MM slave interface
//     input  logic        avs_write,
//     input  logic        avs_read,
//     input  logic [7:0]  avs_address,
//     input  logic [31:0] avs_writedata,
//     output logic [31:0] avs_readdata
// );

//     // =========================================================
//     // Matrix storage
//     // =========================================================

//     logic signed [31:0] A [0:3][0:3];
//     logic signed [31:0] B [0:3][0:3];
//     logic signed [31:0] C [0:3][0:3];

//     // =========================================================
//     // Control / Status
//     // =========================================================

//     logic start;
//     logic done;


//     // =========================================================
//     // Write logic
//     // =========================================================

//     integer i;
//     integer j;

//     always_ff @(posedge clk or posedge reset) begin

//         if (reset) begin

//             start <= 1'b0;
//             done  <= 1'b0;

//             for (i = 0; i < 4; i = i + 1) begin
//                 for (j = 0; j < 4; j = j + 1) begin
//                     A[i][j] <= 32'd0;
//                     B[i][j] <= 32'd0;
//                     C[i][j] <= 32'd0;
//                 end
//             end

//         end

//         else begin

//             if (avs_write) begin

//                 // -------------------------------------------------
//                 // CONTROL
//                 // -------------------------------------------------

//                 if (avs_address == 8'h00) begin
//                     start <= avs_writedata[0];
//                 end

//                 // -------------------------------------------------
//                 // A matrix
//                 // Address range: 0x08 - 0x44
//                 // -------------------------------------------------

//                 else if ((avs_address >= 8'h02) &&
//                          (avs_address <= 8'h11)) begin

//                     case (avs_address)

//                         8'h02: A[0][0] <= avs_writedata;
//                         8'h03: A[0][1] <= avs_writedata;
//                         8'h04: A[0][2] <= avs_writedata;
//                         8'h05: A[0][3] <= avs_writedata;

//                         8'h06: A[1][0] <= avs_writedata;
//                         8'h07: A[1][1] <= avs_writedata;
//                         8'h08: A[1][2] <= avs_writedata;
//                         8'h09: A[1][3] <= avs_writedata;

//                         8'h0A: A[2][0] <= avs_writedata;
//                         8'h0B: A[2][1] <= avs_writedata;
//                         8'h0C: A[2][2] <= avs_writedata;
//                         8'h0D: A[2][3] <= avs_writedata;

//                         8'h0E: A[3][0] <= avs_writedata;
//                         8'h0F: A[3][1] <= avs_writedata;
//                         8'h10: A[3][2] <= avs_writedata;
//                         8'h11: A[3][3] <= avs_writedata;

//                     endcase
//                 end

//                 // -------------------------------------------------
//                 // B matrix
//                 // Address range: 0x48 - 0x84
//                 // -------------------------------------------------

//                 else if ((avs_address >= 8'h12) &&
//                          (avs_address <= 8'h21)) begin

//                     case (avs_address)

//                         8'h12: B[0][0] <= avs_writedata;
//                         8'h13: B[0][1] <= avs_writedata;
//                         8'h14: B[0][2] <= avs_writedata;
//                         8'h15: B[0][3] <= avs_writedata;

//                         8'h16: B[1][0] <= avs_writedata;
//                         8'h17: B[1][1] <= avs_writedata;
//                         8'h18: B[1][2] <= avs_writedata;
//                         8'h19: B[1][3] <= avs_writedata;

//                         8'h1A: B[2][0] <= avs_writedata;
//                         8'h1B: B[2][1] <= avs_writedata;
//                         8'h1C: B[2][2] <= avs_writedata;
//                         8'h1D: B[2][3] <= avs_writedata;

//                         8'h1E: B[3][0] <= avs_writedata;
//                         8'h1F: B[3][1] <= avs_writedata;
//                         8'h20: B[3][2] <= avs_writedata;
//                         8'h21: B[3][3] <= avs_writedata;

//                     endcase
//                 end

//                 // -------------------------------------------------
//                 // C matrix
//                 // Address range: 0x88 - 0xC4
//                 // -------------------------------------------------

//                 else if ((avs_address >= 8'h22) &&
//                          (avs_address <= 8'h31)) begin

//                     case (avs_address)

//                         8'h22: C[0][0] <= avs_writedata;
//                         8'h23: C[0][1] <= avs_writedata;
//                         8'h24: C[0][2] <= avs_writedata;
//                         8'h25: C[0][3] <= avs_writedata;

//                         8'h26: C[1][0] <= avs_writedata;
//                         8'h27: C[1][1] <= avs_writedata;
//                         8'h28: C[1][2] <= avs_writedata;
//                         8'h29: C[1][3] <= avs_writedata;

//                         8'h2A: C[2][0] <= avs_writedata;
//                         8'h2B: C[2][1] <= avs_writedata;
//                         8'h2C: C[2][2] <= avs_writedata;
//                         8'h2D: C[2][3] <= avs_writedata;

//                         8'h2E: C[3][0] <= avs_writedata;
//                         8'h2F: C[3][1] <= avs_writedata;
//                         8'h30: C[3][2] <= avs_writedata;
//                         8'h31: C[3][3] <= avs_writedata;

//                     endcase
//                 end

//             end
//         end
//     end


//     // =========================================================
//     // Read logic
//     // =========================================================

//     always_comb begin

//         avs_readdata = 32'd0;

//         case (avs_address)

//             // CONTROL
//             8'h00:
//                 avs_readdata = {31'd0, start};

//             // STATUS
//             8'h01:
//                 avs_readdata = {31'd0, done};

//             // A
//             8'h02: avs_readdata = A[0][0];
//             8'h03: avs_readdata = A[0][1];
//             8'h04: avs_readdata = A[0][2];
//             8'h05: avs_readdata = A[0][3];

//             8'h06: avs_readdata = A[1][0];
//             8'h07: avs_readdata = A[1][1];
//             8'h08: avs_readdata = A[1][2];
//             8'h09: avs_readdata = A[1][3];

//             8'h0A: avs_readdata = A[2][0];
//             8'h0B: avs_readdata = A[2][1];
//             8'h0C: avs_readdata = A[2][2];
//             8'h0D: avs_readdata = A[2][3];

//             8'h0E: avs_readdata = A[3][0];
//             8'h0F: avs_readdata = A[3][1];
//             8'h10: avs_readdata = A[3][2];
//             8'h11: avs_readdata = A[3][3];

//             // B
//             8'h12: avs_readdata = B[0][0];
//             8'h13: avs_readdata = B[0][1];
//             8'h14: avs_readdata = B[0][2];
//             8'h15: avs_readdata = B[0][3];

//             8'h16: avs_readdata = B[1][0];
//             8'h17: avs_readdata = B[1][1];
//             8'h18: avs_readdata = B[1][2];
//             8'h19: avs_readdata = B[1][3];

//             8'h1A: avs_readdata = B[2][0];
//             8'h1B: avs_readdata = B[2][1];
//             8'h1C: avs_readdata = B[2][2];
//             8'h1D: avs_readdata = B[2][3];

//             8'h1E: avs_readdata = B[3][0];
//             8'h1F: avs_readdata = B[3][1];
//             8'h20: avs_readdata = B[3][2];
//             8'h21: avs_readdata = B[3][3];

//             // C
//             8'h22: avs_readdata = C[0][0];
//             8'h23: avs_readdata = C[0][1];
//             8'h24: avs_readdata = C[0][2];
//             8'h25: avs_readdata = C[0][3];

//             8'h26: avs_readdata = C[1][0];
//             8'h27: avs_readdata = C[1][1];
//             8'h28: avs_readdata = C[1][2];
//             8'h29: avs_readdata = C[1][3];

//             8'h2A: avs_readdata = C[2][0];
//             8'h2B: avs_readdata = C[2][1];
//             8'h2C: avs_readdata = C[2][2];
//             8'h2D: avs_readdata = C[2][3];

//             8'h2E: avs_readdata = C[3][0];
//             8'h2F: avs_readdata = C[3][1];
//             8'h30: avs_readdata = C[3][2];
//             8'h31: avs_readdata = C[3][3];

//             default:
//                 avs_readdata = 32'd0;

//         endcase
//     end

// endmodule


//-----------------------------------Niosv-fpga accelerator module------------------------

module matrix_accelerator (
    input  logic        clk,
    input  logic        reset,

    // Avalon-MM slave interface
    input  logic        avs_write,
    input  logic        avs_read,
    input  logic [7:0]  avs_address,
    input  logic [31:0] avs_writedata,
    output logic [31:0] avs_readdata
);

    // =========================================================
    // Matrix storage
    // =========================================================

    logic signed [31:0] A [0:3][0:3];
    logic signed [31:0] B [0:3][0:3];
    logic signed [31:0] C [0:3][0:3];


    // =========================================================
    // Control / status
    // =========================================================

    logic start;
    logic done;


    // =========================================================
    // Matrix multiplication FSM
    // =========================================================

    typedef enum logic [1:0] {
        IDLE,
        CALCULATE,
        FINISH
    } state_t;

    state_t state;


    // Current matrix position

    logic [1:0] row;
    logic [1:0] col;
    logic [1:0] k;


    // Accumulator

    logic signed [63:0] accumulator;


    // =========================================================
    // Write interface + matrix multiplication
    // =========================================================

    integer i;
    integer j;

    always_ff @(posedge clk or posedge reset) begin

        if (reset) begin

            start       <= 1'b0;
            done        <= 1'b0;

            row         <= 2'd0;
            col         <= 2'd0;
            k           <= 2'd0;

            accumulator <= 64'sd0;

            state       <= IDLE;

            for (i = 0; i < 4; i = i + 1) begin
                for (j = 0; j < 4; j = j + 1) begin
                    A[i][j] <= 32'sd0;
                    B[i][j] <= 32'sd0;
                    C[i][j] <= 32'sd0;
                end
            end

        end

        else begin

            // =================================================
            // Avalon writes
            // =================================================

            if (avs_write && state == IDLE) begin

                // CONTROL
                if (avs_address == 8'h00) begin

                    start <= avs_writedata[0];

                end


                // =================================================
                // Matrix A
                // =================================================

                else begin

                    case (avs_address)

                        8'h02: A[0][0] <= avs_writedata;
                        8'h03: A[0][1] <= avs_writedata;
                        8'h04: A[0][2] <= avs_writedata;
                        8'h05: A[0][3] <= avs_writedata;

                        8'h06: A[1][0] <= avs_writedata;
                        8'h07: A[1][1] <= avs_writedata;
                        8'h08: A[1][2] <= avs_writedata;
                        8'h09: A[1][3] <= avs_writedata;

                        8'h0A: A[2][0] <= avs_writedata;
                        8'h0B: A[2][1] <= avs_writedata;
                        8'h0C: A[2][2] <= avs_writedata;
                        8'h0D: A[2][3] <= avs_writedata;

                        8'h0E: A[3][0] <= avs_writedata;
                        8'h0F: A[3][1] <= avs_writedata;
                        8'h10: A[3][2] <= avs_writedata;
                        8'h11: A[3][3] <= avs_writedata;


                        // =================================================
                        // Matrix B
                        // =================================================

                        8'h12: B[0][0] <= avs_writedata;
                        8'h13: B[0][1] <= avs_writedata;
                        8'h14: B[0][2] <= avs_writedata;
                        8'h15: B[0][3] <= avs_writedata;

                        8'h16: B[1][0] <= avs_writedata;
                        8'h17: B[1][1] <= avs_writedata;
                        8'h18: B[1][2] <= avs_writedata;
                        8'h19: B[1][3] <= avs_writedata;

                        8'h1A: B[2][0] <= avs_writedata;
                        8'h1B: B[2][1] <= avs_writedata;
                        8'h1C: B[2][2] <= avs_writedata;
                        8'h1D: B[2][3] <= avs_writedata;

                        8'h1E: B[3][0] <= avs_writedata;
                        8'h1F: B[3][1] <= avs_writedata;
                        8'h20: B[3][2] <= avs_writedata;
                        8'h21: B[3][3] <= avs_writedata;

                    endcase

                end
            end


            // =================================================
            // Matrix multiplication FSM
            // =================================================

            case (state)

                // -------------------------------------------------
                // IDLE
                // -------------------------------------------------

                IDLE: begin

                    if (avs_write &&
                        avs_address == 8'h00 &&
                        avs_writedata[0] == 1'b1) begin

                        start       <= 1'b1;
                        done        <= 1'b0;

                        row         <= 2'd0;
                        col         <= 2'd0;
                        k           <= 2'd0;
                        accumulator <= 64'sd0;

                        state       <= CALCULATE;
                    end

                end


                // -------------------------------------------------
                // CALCULATE
                // -------------------------------------------------

                CALCULATE: begin

                    if (k == 2'd0) begin

                        // First multiplication

                        accumulator <=
                            A[row][k] * B[k][col];

                        k <= 2'd1;

                    end

                    else if (k < 2'd3) begin

                        // Accumulate next multiplication

                        accumulator <=
                            accumulator +
                            A[row][k] * B[k][col];

                        k <= k + 1'b1;

                    end

                    else begin

                        // Last multiplication

                        C[row][col] <=
                            accumulator +
                            A[row][k] * B[k][col];

                        // Move to next output element

                        k <= 2'd0;

                        if (col == 2'd3) begin

                            col <= 2'd0;

                            if (row == 2'd3) begin

                                // All 16 elements complete

                                state <= FINISH;

                            end

                            else begin

                                row <= row + 1'b1;

                            end

                        end

                        else begin

                            col <= col + 1'b1;

                        end

                        accumulator <= 64'sd0;

                    end

                end


                // -------------------------------------------------
                // FINISH
                // -------------------------------------------------

                FINISH: begin

                    done  <= 1'b1;
                    start <= 1'b0;

                    state <= IDLE;

                end

            endcase

        end
    end


    // =========================================================
    // Avalon-MM READ logic
    // =========================================================

    always_comb begin

        avs_readdata = 32'd0;

        case (avs_address)

            // CONTROL
            8'h00:
                avs_readdata = {31'd0, start};

            // STATUS
            8'h01:
                avs_readdata = {31'd0, done};


            // =================================================
            // A
            // =================================================

            8'h02: avs_readdata = A[0][0];
            8'h03: avs_readdata = A[0][1];
            8'h04: avs_readdata = A[0][2];
            8'h05: avs_readdata = A[0][3];

            8'h06: avs_readdata = A[1][0];
            8'h07: avs_readdata = A[1][1];
            8'h08: avs_readdata = A[1][2];
            8'h09: avs_readdata = A[1][3];

            8'h0A: avs_readdata = A[2][0];
            8'h0B: avs_readdata = A[2][1];
            8'h0C: avs_readdata = A[2][2];
            8'h0D: avs_readdata = A[2][3];

            8'h0E: avs_readdata = A[3][0];
            8'h0F: avs_readdata = A[3][1];
            8'h10: avs_readdata = A[3][2];
            8'h11: avs_readdata = A[3][3];


            // =================================================
            // B
            // =================================================

            8'h12: avs_readdata = B[0][0];
            8'h13: avs_readdata = B[0][1];
            8'h14: avs_readdata = B[0][2];
            8'h15: avs_readdata = B[0][3];

            8'h16: avs_readdata = B[1][0];
            8'h17: avs_readdata = B[1][1];
            8'h18: avs_readdata = B[1][2];
            8'h19: avs_readdata = B[1][3];

            8'h1A: avs_readdata = B[2][0];
            8'h1B: avs_readdata = B[2][1];
            8'h1C: avs_readdata = B[2][2];
            8'h1D: avs_readdata = B[2][3];

            8'h1E: avs_readdata = B[3][0];
            8'h1F: avs_readdata = B[3][1];
            8'h20: avs_readdata = B[3][2];
            8'h21: avs_readdata = B[3][3];


            // =================================================
            // C
            // =================================================

            8'h22: avs_readdata = C[0][0];
            8'h23: avs_readdata = C[0][1];
            8'h24: avs_readdata = C[0][2];
            8'h25: avs_readdata = C[0][3];

            8'h26: avs_readdata = C[1][0];
            8'h27: avs_readdata = C[1][1];
            8'h28: avs_readdata = C[1][2];
            8'h29: avs_readdata = C[1][3];

            8'h2A: avs_readdata = C[2][0];
            8'h2B: avs_readdata = C[2][1];
            8'h2C: avs_readdata = C[2][2];
            8'h2D: avs_readdata = C[2][3];

            8'h2E: avs_readdata = C[3][0];
            8'h2F: avs_readdata = C[3][1];
            8'h30: avs_readdata = C[3][2];
            8'h31: avs_readdata = C[3][3];


            default:
                avs_readdata = 32'd0;

        endcase

    end

endmodule
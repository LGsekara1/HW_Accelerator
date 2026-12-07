module sad_accelerator #(
    parameter BLOCK_SIZE = 5,
    parameter MAX_DISPARITY = 40
)(
    input  logic        clk,
    input  logic        reset_n,

    // Avalon-MM slave
    input  logic        avs_write,
    input  logic        avs_read,
    input  logic [7:0]  avs_address,
    input  logic [31:0] avs_writedata,
    output logic [31:0] avs_readdata
);

    localparam NUM_PIXELS = BLOCK_SIZE * BLOCK_SIZE;

    // ------------------------------------------------------------
    // Pixel storage
    // ------------------------------------------------------------

    logic [7:0] left_block  [0:NUM_PIXELS-1];
    logic [7:0] right_block [0:NUM_PIXELS-1];

    // ------------------------------------------------------------
    // Registers
    // ------------------------------------------------------------

    logic        start;
    logic        busy;
    logic        done;

    logic [12:0] best_sad;
    logic [5:0]  best_disparity;

    // ------------------------------------------------------------
    // SAD calculation
    // ------------------------------------------------------------

    logic [12:0] current_sad;
    logic [5:0]  disparity_counter;
    logic [5:0]  pixel_counter;

    logic [7:0] left_pixel;
    logic [7:0] right_pixel;

    logic [8:0] abs_difference;

    // ------------------------------------------------------------
    // FSM
    // ------------------------------------------------------------

    typedef enum logic [2:0] {
        IDLE,
        CALC,
        CHECK,
        NEXT_DISPARITY,
        FINISH
    } state_t;

    state_t state;

    // ------------------------------------------------------------
    // Absolute difference
    // ------------------------------------------------------------

    always_comb begin

        left_pixel  = left_block[pixel_counter];

        // For the first implementation the right block supplied
        // by software corresponds to the current disparity.
        right_pixel = right_block[pixel_counter];

        if (left_pixel >= right_pixel)
            abs_difference = left_pixel - right_pixel;
        else
            abs_difference = right_pixel - left_pixel;

    end

    // ------------------------------------------------------------
    // Avalon read interface
    // ------------------------------------------------------------

    always_comb begin

        avs_readdata = 32'd0;

        if (avs_read) begin

            case (avs_address)

                // STATUS
                8'h01:
                    avs_readdata = {
                        30'd0,
                        done,
                        busy
                    };

                // BEST SAD
                8'h02:
                    avs_readdata = {
                        19'd0,
                        best_sad
                    };

                // BEST DISPARITY
                8'h03:
                    avs_readdata = {
                        26'd0,
                        best_disparity
                    };

                default:
                    avs_readdata = 32'd0;

            endcase

        end
    end

    // ------------------------------------------------------------
    // Avalon write interface
    // ------------------------------------------------------------

    integer i;

    always_ff @(posedge clk or negedge reset_n) begin

        if (!reset_n) begin

            start <= 1'b0;

            for (i = 0; i < NUM_PIXELS; i = i + 1) begin
                left_block[i]  <= 8'd0;
                right_block[i] <= 8'd0;
            end

        end
        else begin

            start <= 1'b0;

            if (avs_write) begin

                case (avs_address)

                    // CONTROL
                    8'h00: begin
                        start <= avs_writedata[0];
                    end

                    // LEFT BLOCK
                    default: begin

                        if ((avs_address >= 8'h04) &&
                            (avs_address < 8'h04 + NUM_PIXELS)) begin

                            left_block[
                                avs_address - 8'h04
                            ] <= avs_writedata[7:0];

                        end

                        // RIGHT BLOCK
                        else if ((avs_address >= 8'h20) &&
                                 (avs_address < 8'h20 + NUM_PIXELS)) begin

                            right_block[
                                avs_address - 8'h20
                            ] <= avs_writedata[7:0];

                        end

                    end

                endcase

            end

        end

    end

    // ------------------------------------------------------------
    // SAD FSM
    // ------------------------------------------------------------

    always_ff @(posedge clk or negedge reset_n) begin

        if (!reset_n) begin

            state            <= IDLE;
            busy             <= 1'b0;
            done             <= 1'b0;

            current_sad      <= 13'd0;
            best_sad         <= 13'd8191;

            disparity_counter <= 6'd0;
            pixel_counter     <= 6'd0;

            best_disparity    <= 6'd0;

        end

        else begin

            case (state)

                // ------------------------------------------------
                // IDLE
                // ------------------------------------------------

                IDLE: begin

                    busy <= 1'b0;
                    done <= 1'b0;

                    if (start) begin

                        busy <= 1'b1;

                        current_sad       <= 13'd0;
                        best_sad           <= 13'd8191;
                        best_disparity     <= 6'd0;

                        disparity_counter  <= 6'd0;
                        pixel_counter      <= 6'd0;

                        state <= CALC;

                    end

                end


                // ------------------------------------------------
                // Calculate SAD for one disparity
                // ------------------------------------------------

                CALC: begin

                    current_sad <=
                        current_sad + abs_difference;

                    if (pixel_counter == NUM_PIXELS-1) begin

                        state <= CHECK;

                    end
                    else begin

                        pixel_counter <= pixel_counter + 1;

                    end

                end


                // ------------------------------------------------
                // Compare SAD against best
                // ------------------------------------------------

                CHECK: begin

                    if (current_sad + abs_difference < best_sad) begin

                        best_sad <=
                            current_sad + abs_difference;

                        best_disparity <=
                            disparity_counter;

                    end

                    state <= NEXT_DISPARITY;

                end


                // ------------------------------------------------
                // Move to next disparity
                // ------------------------------------------------

                NEXT_DISPARITY: begin

                    if (disparity_counter ==
                        MAX_DISPARITY-1) begin

                        state <= FINISH;

                    end
                    else begin

                        disparity_counter <=
                            disparity_counter + 1;

                        pixel_counter <= 0;

                        current_sad <= 0;

                        state <= CALC;

                    end

                end


                // ------------------------------------------------
                // Finished
                // ------------------------------------------------

                FINISH: begin

                    busy <= 1'b0;
                    done <= 1'b1;

                    state <= IDLE;

                end

            endcase

        end

    end

endmodule
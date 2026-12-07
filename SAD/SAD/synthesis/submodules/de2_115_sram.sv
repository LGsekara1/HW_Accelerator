module de2_115_sram (
    input  logic        clk,
    input  logic        reset,
    input  logic [18:0] address,
    input  logic [3:0]  byteenable,
    input  logic        read,
    input  logic        write,
    input  logic [31:0] writedata,
    output logic [31:0] readdata,
    output logic        waitrequest,
    inout  wire  [15:0] SRAM_DQ,
    output logic [19:0] SRAM_ADDR,
    output logic        SRAM_LB_N,
    output logic        SRAM_UB_N,
    output logic        SRAM_CE_N,
    output logic        SRAM_OE_N,
    output logic        SRAM_WE_N
);
    typedef enum logic [3:0] {
        IDLE, SETUP, WRITE_PULSE, WRITE_HOLD,
        READ_WAIT, READ_SAMPLE, NEXT_HALF, COMPLETE
    } state_t;

    state_t state;
    logic [15:0] write_data;
    logic [15:0] upper_write_data;
    logic [1:0] upper_byteenable;
    logic write_cycle;
    logic second_half;
    logic drive_data;
    logic [15:0] read_data;

    assign SRAM_DQ = drive_data ? write_data : 16'hzzzz;
    assign read_data = {SRAM_UB_N ? 8'h00 : SRAM_DQ[15:8],
                        SRAM_LB_N ? 8'h00 : SRAM_DQ[7:0]};

    // Avalon holds the command until the pin cycle and any write hold finish.
    assign waitrequest = reset || state != COMPLETE;

    // At 50 MHz each phase is 20 ns. Register the pin controls so that WE#
    // alone ends the write and address, byte enables and data stay stable.
    always_ff @(posedge clk) begin
        if (reset) begin
            state       <= IDLE;
            SRAM_ADDR   <= '0;
            SRAM_LB_N   <= 1'b1;
            SRAM_UB_N   <= 1'b1;
            SRAM_CE_N   <= 1'b1;
            SRAM_OE_N   <= 1'b1;
            SRAM_WE_N   <= 1'b1;
            drive_data  <= 1'b0;
            write_data  <= '0;
            upper_write_data <= '0;
            upper_byteenable <= '0;
            write_cycle <= 1'b0;
            second_half <= 1'b0;
            readdata    <= '0;
        end else begin
            case (state)
                IDLE: begin
                    if (read || write) begin
                        readdata <= '0;
                        if (byteenable != 4'b0000) begin
                            // A 32-bit Avalon word spans two 16-bit SRAM addresses.
                            // A byte or halfword request can skip the unused half.
                            SRAM_ADDR <= {address, byteenable[1:0] == 2'b00};
                            {SRAM_UB_N, SRAM_LB_N} <= byteenable[1:0] != 2'b00
                                                    ? ~byteenable[1:0] : ~byteenable[3:2];
                            write_data <= byteenable[1:0] != 2'b00
                                          ? writedata[15:0] : writedata[31:16];
                            upper_write_data <= writedata[31:16];
                            upper_byteenable <= byteenable[3:2];
                            second_half <= byteenable[1:0] != 2'b00 && byteenable[3:2] != 2'b00;
                            write_cycle <= write;
                            drive_data <= write;
                            SRAM_CE_N <= 1'b0;
                            state <= SETUP;
                        end else begin
                            state <= COMPLETE;
                        end
                    end
                end
                SETUP: begin
                    if (write_cycle) begin
                        SRAM_WE_N <= 1'b0;
                        state <= WRITE_PULSE;
                    end else begin
                        SRAM_OE_N <= 1'b0;
                        state <= READ_WAIT;
                    end
                end
                WRITE_PULSE: begin
                    SRAM_WE_N <= 1'b1;
                    state <= WRITE_HOLD;
                end
                WRITE_HOLD: begin
                    drive_data <= 1'b0;
                    SRAM_CE_N <= 1'b1;
                    state <= second_half ? NEXT_HALF : COMPLETE;
                end
                READ_WAIT: state <= READ_SAMPLE;
                READ_SAMPLE: begin
                    if (SRAM_ADDR[0])
                        readdata[31:16] <= read_data;
                    else
                        readdata[15:0] <= read_data;
                    SRAM_OE_N <= 1'b1;
                    SRAM_CE_N <= 1'b1;
                    state <= second_half ? NEXT_HALF : COMPLETE;
                end
                NEXT_HALF: begin
                    SRAM_ADDR[0] <= 1'b1;
                    {SRAM_UB_N, SRAM_LB_N} <= ~upper_byteenable;
                    write_data <= upper_write_data;
                    drive_data <= write_cycle;
                    SRAM_CE_N <= 1'b0;
                    second_half <= 1'b0;
                    state <= SETUP;
                end
                COMPLETE: state <= IDLE;
                default: state <= IDLE;
            endcase
        end
    end
endmodule

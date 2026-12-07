module customip (
    input  logic        clk,
    input  logic        reset,

    input  logic        avs_write,
    input  logic        avs_read,
    input  logic [1:0]  avs_address,
    input  logic [31:0] avs_writedata,
    output logic [31:0] avs_readdata
);

    logic [31:0] reg0;
    logic [31:0] reg1;

    // Write registers
    always_ff @(posedge clk or posedge reset) begin
        if (reset) begin
            reg0 <= 32'd0;
            reg1 <= 32'd0;
        end
        else begin
            if (avs_write) begin
                case (avs_address)

                    2'd0:
                        reg0 <= avs_writedata;

                    2'd1:
                        reg1 <= avs_writedata;

                    default:
                        ;
                endcase
            end
        end
    end

    // Read registers / result
    always_comb begin

        case (avs_address)

            2'd0:
                avs_readdata = reg0;

            2'd1:
                avs_readdata = reg1;

            2'd2:
                avs_readdata = reg0 + reg1;

            default:
                avs_readdata = 32'd0;

        endcase

    end

endmodule
`timescale 1ns/1ps
// Service probe for the parent project's x16 bridge, not a vendor timing model.
module tb_sram_word_service;
    bit clk, reset = 1, read, write;
    always #10 clk = !clk;
    logic [18:0] address = 0;
    wire [3:0] byteenable = 4'hf;
    logic [31:0] writedata;
    wire [31:0] readdata;
    wire waitrequest, SRAM_LB_N, SRAM_UB_N, SRAM_CE_N, SRAM_OE_N, SRAM_WE_N;
    wire [19:0] SRAM_ADDR;
    tri [15:0] SRAM_DQ;
    de2_115_sram dut (.*);

    localparam WORDS = 32;
    logic [15:0] mem[0:2*WORDS-1];
    int cycle = 0, pulses = 0;
    always @(posedge clk) cycle <= cycle + 1;
    assign SRAM_DQ = !SRAM_CE_N && !SRAM_OE_N ? mem[SRAM_ADDR] : 16'hzzzz;
    always @(posedge SRAM_WE_N) if (!reset) begin
        if ({SRAM_CE_N, SRAM_UB_N, SRAM_LB_N, SRAM_OE_N} !== 4'b0001 || SRAM_ADDR !== pulses[19:0])
            $fatal(1, "unexpected SRAM write controls or address at halfword %0d", pulses);
        mem[SRAM_ADDR] = SRAM_DQ;
        pulses++;
    end

    function automatic logic [31:0] pattern(input int i);
        return 32'hcafe1357 ^ (i * 32'h10203041);
    endfunction

    task automatic stream(input bit writing);
        int last, gap, lo, hi;
        last = -1; lo = 1000; hi = 0;
        for (int i=0; i<WORDS; i++) begin
            @(negedge clk);
            read = !writing; write = writing; address = i; writedata = pattern(i);
            do @(posedge clk); while (waitrequest);
            if (writing && pulses != 2*(i+1)) $fatal(1, "accepted before both physical write pulses");
            if (!writing && readdata !== pattern(i)) $fatal(1, "bad read at word %0d: %h", i, readdata);
            if (last >= 0) begin
                gap = cycle-last;
                if (gap < lo) lo = gap;
                if (gap > hi) hi = gap;
            end
            last = cycle;
        end
        @(negedge clk); read = 0; write = 0;
        if (lo != 9 || hi != 9) $fatal(1, "unexpected word-service interval %0d..%0d", lo, hi);
        $display("SRAM write=%0d: %0d consecutive full words, min/max gap %0d/%0d clocks", writing, WORDS, lo, hi);
    endtask

    initial begin
        repeat (3) @(negedge clk); reset = 0;
        stream(1); stream(0);
        $display("PASS SRAM full-word service and pin-side readback"); $finish;
    end
    initial begin repeat (1000) @(posedge clk); $fatal(1, "timeout"); end
endmodule

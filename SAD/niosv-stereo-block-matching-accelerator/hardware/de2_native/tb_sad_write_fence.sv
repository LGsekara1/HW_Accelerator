`timescale 1ns/1ps
module tb_sad_write_fence;
 reg clk=0,reset=1,s_write=0,m_waitrequest=1,m_readdatavalid=0;
 always #5 clk=!clk;
 reg [31:0] m_readdata=0,s_writedata=0;
 reg [24:0] s_address=0; reg [3:0] s_burstcount=0;
 wire [31:0] m_address,m_writedata; wire s_waitrequest,s_writeresponsevalid,m_write,m_read; wire [1:0] s_response;
 sad_write_fence dut(.*);
 task burst(input integer n,input integer base);
 integer i;
 begin
   s_address=base;s_burstcount=n;
   for(i=0;i<n;i=i+1) begin
     s_write=0;m_waitrequest=0;
     repeat(i%3) begin #1;if(m_write || m_read || s_writeresponsevalid) $fatal; @(negedge clk);end
     s_write=1;s_writedata=32'hfedcba98-i;m_waitrequest=1;
     repeat(1+i%3) begin #1;
       if(!s_waitrequest || !m_write || m_read || s_writeresponsevalid || m_address !== 32'h08000000+4*(base+i) || m_writedata!==s_writedata) $fatal(1,"stalled beat");
       @(negedge clk);
     end
     m_waitrequest=0;#1;if(s_waitrequest || !m_write || s_writeresponsevalid) $fatal;
     @(negedge clk);
   end
   // An eager next request must not pass the fence. The read may stall.
   s_address=1234;s_burstcount=1;m_waitrequest=1;
   repeat(3) begin #1;if(!s_waitrequest || m_write || !m_read || m_address!==32'h08000000+4*(base+n-1) || s_writeresponsevalid) $fatal(1,"fence address/order");@(negedge clk);end
   m_waitrequest=0;@(negedge clk);
   repeat(7) begin #1;if(!s_waitrequest || m_write || m_read || s_writeresponsevalid) $fatal(1,"early response");@(negedge clk);end
   s_write=0;m_readdatavalid=1;@(negedge clk);m_readdatavalid=0;
   if(!s_writeresponsevalid || s_response!==0) $fatal(1,"missing response");
   @(negedge clk);if(s_writeresponsevalid) $fatal(1,"duplicate response");
 end endtask
 integer n;
 initial begin repeat(3) @(negedge clk);reset=0;
 for(n=1;n<=8;n=n+1) burst(n,32'h02000000-n);
 burst(8,0);burst(3,1021);
 $display("PASS fence: 1..8 beats, high/low addresses, gaps, backpressure, delayed nonposted completion");$finish;end
 initial #20000 $fatal(1,"timeout");
endmodule

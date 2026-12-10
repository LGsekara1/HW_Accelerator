// Single clock. One SAD burst in flight, no posted completion.
module sad_write_fence(input wire clk, reset,
 input wire [24:0] s_address, input wire [3:0] s_burstcount,
 input wire s_write, input wire [31:0] s_writedata,
 output wire s_waitrequest, output reg s_writeresponsevalid, output wire [1:0] s_response,
 output wire [31:0] m_address, m_writedata, output wire m_read, m_write,
 input wire m_waitrequest, m_readdatavalid, input wire [31:0] m_readdata);
 localparam DATA=0, FENCE=1, WAIT_DATA=2;
 reg [1:0] state;
 reg [3:0] remaining;
 reg [24:0] word_addr;
 wire [24:0] current=(remaining!=0 || state!=DATA)?word_addr:s_address;
 assign m_address={5'b00001,current,2'b00}; // 128 MiB window at 0x08000000
 assign m_writedata=s_writedata;
 assign m_write=!reset && state==DATA && s_write;
 assign m_read=!reset && state==FENCE;
 assign s_waitrequest=reset || state!=DATA || m_waitrequest;
 assign s_response=2'b00;
 always @(posedge clk) begin
   if(reset) begin state<=DATA; remaining<=0; word_addr<=0; s_writeresponsevalid<=0; end
   else begin
     s_writeresponsevalid<=0;
     case(state)
       DATA: if(s_write && !s_waitrequest) begin
         if((remaining==0?s_burstcount:remaining)==1) begin
           remaining<=0; word_addr<=current; state<=FENCE;
         end else begin
           remaining<=(remaining==0?s_burstcount:remaining)-1'b1;
           word_addr<=current+1'b1;
         end
       end
       FENCE: if(!m_waitrequest) state<=WAIT_DATA;
       WAIT_DATA: if(m_readdatavalid) begin s_writeresponsevalid<=1; state<=DATA; end
     endcase
   end
 end
endmodule

package require -exact qsys 16.1
set_module_property NAME sad_write_fence
set_module_property VERSION 1.0
add_fileset synth QUARTUS_SYNTH ""
set_fileset_property synth TOP_LEVEL sad_write_fence
add_fileset_file sad_write_fence.sv SYSTEM_VERILOG PATH sad_write_fence.sv
add_interface clk clock end
add_interface_port clk clk clk Input 1
add_interface reset reset end
set_interface_property reset associatedClock clk
set_interface_property reset synchronousEdges BOTH
add_interface_port reset reset reset Input 1
add_interface s avalon end
add_interface m avalon start
foreach iface {s m} {
 set_interface_property $iface associatedClock clk
 set_interface_property $iface associatedReset reset
}
set_interface_property s addressUnits WORDS
set_interface_property s burstcountUnits WORDS
set_interface_property s constantBurstBehavior true
set_interface_property s maximumPendingWriteTransactions 1
foreach {r d w} {address Input 25 burstcount Input 4 write Input 1 writedata Input 32 waitrequest Output 1 writeresponsevalid Output 1 response Output 2} {add_interface_port s s_$r $r $d $w}
set_interface_property m addressUnits SYMBOLS
set_interface_property m maximumPendingReadTransactions 1
foreach {r d w} {address Output 32 write Output 1 writedata Output 32 waitrequest Input 1 read Output 1 readdata Input 32 readdatavalid Input 1} {add_interface_port m m_$r $r $d $w}

package require -exact qsys 16.1

set_module_property NAME de2_115_sram
set_module_property VERSION 1.0
set_module_property DISPLAY_NAME "DE2-115 asynchronous SRAM controller"
set_module_property GROUP "Memory Interfaces"

foreach fileset {QUARTUS_SYNTH SIM_VERILOG} {
    add_fileset $fileset $fileset ""
    set_fileset_property $fileset TOP_LEVEL de2_115_sram
    add_fileset_file de2_115_sram.sv SYSTEM_VERILOG PATH de2_115_sram.sv TOP_LEVEL_FILE
}

add_interface clk clock end
add_interface_port clk clk clk Input 1
add_interface reset reset end
set_interface_property reset associatedClock clk
set_interface_property reset synchronousEdges BOTH
add_interface_port reset reset reset Input 1

add_interface avalon_sram_slave avalon end
set_interface_property avalon_sram_slave associatedClock clk
set_interface_property avalon_sram_slave associatedReset reset
set_interface_property avalon_sram_slave addressUnits WORDS
set_interface_property avalon_sram_slave isMemoryDevice true
set_interface_property avalon_sram_slave readLatency 0
foreach {role direction width} {
    address Input 19 byteenable Input 4 read Input 1 write Input 1 writedata Input 32
    readdata Output 32 waitrequest Output 1
} {
    add_interface_port avalon_sram_slave $role $role $direction $width
}

add_interface external_interface conduit end
foreach {port direction width} {
    DQ Bidir 16 ADDR Output 20 LB_N Output 1 UB_N Output 1
    CE_N Output 1 OE_N Output 1 WE_N Output 1
} {
    add_interface_port external_interface SRAM_$port $port $direction $width
}

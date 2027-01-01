set top    [lindex $argv 0]
set period [lindex $argv 1]
set part   xc7z020clg400-1
set root   [file normalize [file join [file dirname [info script]] ..]]
set out    [file join $root fpga ooc_$top]
file mkdir $out

read_verilog -sv [list \
  $root/rtl/pkg/nbody_formats_pkg.sv \
  $root/rtl/pkg/nbody_types_pkg.sv ]
read_verilog -sv [glob $root/rtl/common/*.sv $root/rtl/arith/*.sv $root/rtl/core/*.sv $root/rtl/axi/*.sv]
read_mem $root/rtl/arith/rsqrt_table.mem  

synth_design -top $top -part $part -mode out_of_context -flatten_hierarchy rebuilt \
  -verilog_define NB_USE_XPM
create_clock -period $period -name clk [get_ports clk]

opt_design
place_design
phys_opt_design
route_design

report_utilization        -file $out/util.rpt
report_utilization -hierarchical -file $out/util_hier.rpt
report_timing_summary     -file $out/timing.rpt
report_methodology        -file $out/methodology.rpt
report_drc                -file $out/drc.rpt

set wns  [get_property SLACK [get_timing_paths -max_paths 1 -nworst 1 -setup]]
set fmax [expr {1000.0 / ($period - $wns)}]
set dsp  [llength [get_cells -hier -filter {REF_NAME =~ DSP48*}]]
puts "OOC $top @ $period ns: WNS = $wns ns, fmax ~ [format %.1f $fmax] MHz, DSP = $dsp"
puts "reports: $out"
# TODO

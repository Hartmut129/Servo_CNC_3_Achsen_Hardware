EESchema Schematic File Version 4
EELAYER 30 0
EELAYER END
$Descr A4 11693 8268
encoding utf-8
Sheet 1 9
Title ""
Date ""
Rev ""
Comp ""
Comment1 ""
Comment2 ""
Comment3 ""
Comment4 ""
$EndDescr
$Comp
L Nucleo_Servoheader-rescue:USB_B_Mini-Connector J1
U 1 1 612C690E
P 1000 6750
F 0 "J1" H 1057 7217 50  0000 C CNN
F 1 "USB_B_Mini" H 1057 7126 50  0000 C CNN
F 2 "Connector_USB:USB_Mini-B_Wuerth_65100516121_Horizontal" H 1150 6700 50  0001 C CNN
F 3 "~" H 1150 6700 50  0001 C CNN
	1    1000 6750
	1    0    0    -1  
$EndComp
$Comp
L Device:C_Small C1
U 1 1 612C9233
P 900 7350
F 0 "C1" H 992 7396 50  0000 L CNN
F 1 "100n" H 992 7305 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 900 7350 50  0001 C CNN
F 3 "~" H 900 7350 50  0001 C CNN
	1    900  7350
	1    0    0    -1  
$EndComp
$Comp
L Device:R_Small R7
U 1 1 6129F4DF
P 2900 6750
F 0 "R7" V 2704 6750 50  0000 C CNN
F 1 "22" V 2795 6750 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2900 6750 50  0001 C CNN
F 3 "~" H 2900 6750 50  0001 C CNN
	1    2900 6750
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R8
U 1 1 612A007F
P 2900 6850
F 0 "R8" V 2700 6850 50  0000 C CNN
F 1 "22" V 2800 6850 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2900 6850 50  0001 C CNN
F 3 "~" H 2900 6850 50  0001 C CNN
	1    2900 6850
	0    -1   -1   0   
$EndComp
Wire Wire Line
	2700 6750 2800 6750
Wire Wire Line
	2700 6900 2700 6850
Wire Wire Line
	2700 6850 2800 6850
Wire Wire Line
	2150 6500 1650 6500
Wire Wire Line
	1650 6500 1650 6550
Wire Wire Line
	1650 6550 1300 6550
Wire Wire Line
	1000 7150 1000 7200
Wire Wire Line
	1000 7200 2150 7200
Wire Wire Line
	2150 7200 2150 7100
Wire Wire Line
	900  7250 900  7150
$Comp
L power:GNDD #PWR02
U 1 1 612A778E
P 900 7500
F 0 "#PWR02" H 900 7250 50  0001 C CNN
F 1 "GNDD" H 904 7345 50  0000 C CNN
F 2 "" H 900 7500 50  0001 C CNN
F 3 "" H 900 7500 50  0001 C CNN
	1    900  7500
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR05
U 1 1 612A7C81
P 2150 7300
F 0 "#PWR05" H 2150 7050 50  0001 C CNN
F 1 "GNDD" H 2154 7145 50  0000 C CNN
F 2 "" H 2150 7300 50  0001 C CNN
F 3 "" H 2150 7300 50  0001 C CNN
	1    2150 7300
	1    0    0    -1  
$EndComp
Wire Wire Line
	2150 7300 2150 7200
Connection ~ 2150 7200
Wire Wire Line
	900  7500 900  7450
Wire Wire Line
	3200 6750 3100 6750
Wire Wire Line
	3200 6850 3000 6850
Text Label 3200 6750 0    50   ~ 0
D+
Text Label 3200 6850 0    50   ~ 0
D-
$Comp
L power:GNDD #PWR08
U 1 1 612AB1BB
P 3500 5550
F 0 "#PWR08" H 3500 5300 50  0001 C CNN
F 1 "GNDD" H 3504 5395 50  0000 C CNN
F 2 "" H 3500 5550 50  0001 C CNN
F 3 "" H 3500 5550 50  0001 C CNN
	1    3500 5550
	1    0    0    -1  
$EndComp
Wire Wire Line
	4400 5350 4400 5450
Wire Wire Line
	3500 5450 3500 5350
Wire Wire Line
	3500 5550 3500 5450
Connection ~ 3500 5450
Wire Wire Line
	3600 5350 3600 5450
Connection ~ 3600 5450
Wire Wire Line
	3600 5450 3500 5450
Wire Wire Line
	3700 5350 3700 5450
Connection ~ 3700 5450
Wire Wire Line
	3700 5450 3600 5450
Wire Wire Line
	3700 5450 3800 5450
Wire Wire Line
	3800 5450 3800 5350
Connection ~ 3800 5450
Wire Wire Line
	3800 5450 3900 5450
Wire Wire Line
	3900 5450 3900 5350
Connection ~ 3900 5450
Wire Wire Line
	3900 5450 4000 5450
Connection ~ 4000 5450
Wire Wire Line
	4000 5450 4000 5350
Wire Wire Line
	4100 5350 4100 5450
Wire Wire Line
	4000 5450 4100 5450
Connection ~ 4100 5450
Wire Wire Line
	4100 5450 4200 5450
Wire Wire Line
	4200 5350 4200 5450
Connection ~ 4200 5450
Wire Wire Line
	4200 5450 4300 5450
Wire Wire Line
	4300 5350 4300 5450
Connection ~ 4300 5450
Wire Wire Line
	4300 5450 4400 5450
Text Label 10150 5100 2    50   ~ 0
MISO
Text Label 10150 5500 2    50   ~ 0
MOSI
Text Label 10150 5600 2    50   ~ 0
SCK
Text Label 10150 5400 2    50   ~ 0
RESET
Text Label 10150 5300 2    50   ~ 0
D|~C
$Comp
L power:GNDD #PWR043
U 1 1 612B80A6
P 10000 5850
F 0 "#PWR043" H 10000 5600 50  0001 C CNN
F 1 "GNDD" H 10004 5695 50  0000 C CNN
F 2 "" H 10000 5850 50  0001 C CNN
F 3 "" H 10000 5850 50  0001 C CNN
	1    10000 5850
	1    0    0    -1  
$EndComp
$Comp
L power:GNDA #PWR015
U 1 1 612B8F57
P 4600 5550
F 0 "#PWR015" H 4600 5300 50  0001 C CNN
F 1 "GNDA" H 4605 5377 50  0000 C CNN
F 2 "" H 4600 5550 50  0001 C CNN
F 3 "" H 4600 5550 50  0001 C CNN
	1    4600 5550
	1    0    0    -1  
$EndComp
Wire Wire Line
	4600 5550 4600 5350
$Comp
L Device:Ferrite_Bead_Small FB1
U 1 1 612D1251
P 2100 1100
F 0 "FB1" V 1863 1100 50  0000 C CNN
F 1 "Ferrite_Bead_Small" V 1954 1100 50  0000 C CNN
F 2 "Inductor_SMD:L_0805_2012Metric" V 2030 1100 50  0001 C CNN
F 3 "~" H 2100 1100 50  0001 C CNN
	1    2100 1100
	0    1    1    0   
$EndComp
Wire Wire Line
	4000 1350 4000 1100
Wire Wire Line
	4000 1100 2200 1100
$Comp
L power:+3.3V #PWR010
U 1 1 612D380F
P 3800 1350
F 0 "#PWR010" H 3800 1200 50  0001 C CNN
F 1 "+3.3V" V 3800 1600 50  0000 C CNN
F 2 "" H 3800 1350 50  0001 C CNN
F 3 "" H 3800 1350 50  0001 C CNN
	1    3800 1350
	1    0    0    -1  
$EndComp
$Comp
L power:+5V #PWR012
U 1 1 612D4C45
P 3900 1350
F 0 "#PWR012" H 3900 1200 50  0001 C CNN
F 1 "+5V" V 3900 1550 50  0000 C CNN
F 2 "" H 3900 1350 50  0001 C CNN
F 3 "" H 3900 1350 50  0001 C CNN
	1    3900 1350
	1    0    0    -1  
$EndComp
$Comp
L power:VDDA #PWR014
U 1 1 612D5A32
P 4600 1350
F 0 "#PWR014" H 4600 1200 50  0001 C CNN
F 1 "VDDA" H 4615 1523 50  0000 C CNN
F 2 "" H 4600 1350 50  0001 C CNN
F 3 "" H 4600 1350 50  0001 C CNN
	1    4600 1350
	1    0    0    -1  
$EndComp
$Comp
L power:+12V #PWR01
U 1 1 612D632F
P 700 850
F 0 "#PWR01" H 700 700 50  0001 C CNN
F 1 "+12V" H 715 1023 50  0000 C CNN
F 2 "" H 700 850 50  0001 C CNN
F 3 "" H 700 850 50  0001 C CNN
	1    700  850 
	1    0    0    -1  
$EndComp
$Comp
L Device:D D1
U 1 1 612D6BC3
P 1600 1100
F 0 "D1" H 1600 883 50  0000 C CNN
F 1 "D" H 1600 974 50  0000 C CNN
F 2 "Diode_SMD:D_SOD-123" H 1600 1100 50  0001 C CNN
F 3 "~" H 1600 1100 50  0001 C CNN
	1    1600 1100
	-1   0    0    1   
$EndComp
Wire Wire Line
	700  850  700  1100
Wire Wire Line
	700  1100 1450 1100
Wire Wire Line
	1750 1100 2000 1100
Wire Wire Line
	10900 2550 11100 2550
Wire Wire Line
	11100 2550 11100 1650
Wire Wire Line
	11100 1650 10900 1650
Wire Wire Line
	11100 1650 11100 750 
Wire Wire Line
	11100 750  10900 750 
Connection ~ 11100 1650
$Comp
L power:GNDPWR #PWR047
U 1 1 612E0D73
P 11000 3100
F 0 "#PWR047" H 11000 2900 50  0001 C CNN
F 1 "GNDPWR" H 11004 2946 50  0000 C CNN
F 2 "" H 11000 3050 50  0001 C CNN
F 3 "" H 11000 3050 50  0001 C CNN
	1    11000 3100
	1    0    0    -1  
$EndComp
$Comp
L Device:Fuse_Small F1
U 1 1 612E3B80
P 4300 6450
F 0 "F1" H 4300 6635 50  0000 C CNN
F 1 "Fuse_Small" H 4300 6544 50  0000 C CNN
F 2 "Fuse:Fuse_Blade_ATO_directSolder" H 4300 6450 50  0001 C CNN
F 3 "~" H 4300 6450 50  0001 C CNN
	1    4300 6450
	1    0    0    -1  
$EndComp
$Comp
L power:VPP #PWR016
U 1 1 612E5C85
P 4650 6350
F 0 "#PWR016" H 4650 6200 50  0001 C CNN
F 1 "VPP" H 4665 6523 50  0000 C CNN
F 2 "" H 4650 6350 50  0001 C CNN
F 3 "" H 4650 6350 50  0001 C CNN
	1    4650 6350
	1    0    0    -1  
$EndComp
$Comp
L power:VPP #PWR048
U 1 1 612E643F
P 11100 700
F 0 "#PWR048" H 11100 550 50  0001 C CNN
F 1 "VPP" H 11115 873 50  0000 C CNN
F 2 "" H 11100 700 50  0001 C CNN
F 3 "" H 11100 700 50  0001 C CNN
	1    11100 700 
	1    0    0    -1  
$EndComp
Wire Wire Line
	11100 700  11100 750 
Connection ~ 11100 750 
Wire Wire Line
	4400 6450 4650 6450
Wire Wire Line
	4650 6450 4650 6350
$Comp
L Device:CP_Small C2
U 1 1 612F01D8
P 4750 7150
F 0 "C2" H 4838 7196 50  0000 L CNN
F 1 "1000µ" H 4838 7105 50  0000 L CNN
F 2 "Capacitor_THT:C_Radial_D12.5mm_H20.0mm_P5.00mm" H 4750 7150 50  0001 C CNN
F 3 "~" H 4750 7150 50  0001 C CNN
	1    4750 7150
	1    0    0    -1  
$EndComp
$Comp
L Device:CP_Small C3
U 1 1 612F10A2
P 5150 7150
F 0 "C3" H 5238 7196 50  0000 L CNN
F 1 "1000µ" H 5238 7105 50  0000 L CNN
F 2 "Capacitor_THT:C_Radial_D12.5mm_H20.0mm_P5.00mm" H 5150 7150 50  0001 C CNN
F 3 "~" H 5150 7150 50  0001 C CNN
	1    5150 7150
	1    0    0    -1  
$EndComp
$Comp
L Device:CP_Small C4
U 1 1 612F1419
P 5550 7150
F 0 "C4" H 5638 7196 50  0000 L CNN
F 1 "1000µ" H 5638 7105 50  0000 L CNN
F 2 "Capacitor_THT:C_Radial_D12.5mm_H20.0mm_P5.00mm" H 5550 7150 50  0001 C CNN
F 3 "~" H 5550 7150 50  0001 C CNN
	1    5550 7150
	1    0    0    -1  
$EndComp
$Comp
L Device:CP_Small C5
U 1 1 612F16AE
P 5950 7150
F 0 "C5" H 6038 7196 50  0000 L CNN
F 1 "1000µ" H 6038 7105 50  0000 L CNN
F 2 "Capacitor_THT:C_Radial_D12.5mm_H20.0mm_P5.00mm" H 5950 7150 50  0001 C CNN
F 3 "~" H 5950 7150 50  0001 C CNN
	1    5950 7150
	1    0    0    -1  
$EndComp
$Comp
L Device:CP_Small C6
U 1 1 612F1C26
P 6350 7150
F 0 "C6" H 6438 7196 50  0000 L CNN
F 1 "1000µ" H 6438 7105 50  0000 L CNN
F 2 "Capacitor_THT:C_Radial_D12.5mm_H20.0mm_P5.00mm" H 6350 7150 50  0001 C CNN
F 3 "~" H 6350 7150 50  0001 C CNN
	1    6350 7150
	1    0    0    -1  
$EndComp
$Comp
L power:VPP #PWR018
U 1 1 612F1FF8
P 5550 6900
F 0 "#PWR018" H 5550 6750 50  0001 C CNN
F 1 "VPP" H 5565 7073 50  0000 C CNN
F 2 "" H 5550 6900 50  0001 C CNN
F 3 "" H 5550 6900 50  0001 C CNN
	1    5550 6900
	1    0    0    -1  
$EndComp
$Comp
L power:GNDPWR #PWR019
U 1 1 612F249F
P 5550 7400
F 0 "#PWR019" H 5550 7200 50  0001 C CNN
F 1 "GNDPWR" H 5554 7246 50  0000 C CNN
F 2 "" H 5550 7350 50  0001 C CNN
F 3 "" H 5550 7350 50  0001 C CNN
	1    5550 7400
	1    0    0    -1  
$EndComp
Wire Wire Line
	4750 7250 4750 7300
Wire Wire Line
	4750 7300 5150 7300
Wire Wire Line
	6350 7300 6350 7250
Wire Wire Line
	5950 7250 5950 7300
Connection ~ 5950 7300
Wire Wire Line
	5950 7300 6350 7300
Wire Wire Line
	5550 7250 5550 7300
Connection ~ 5550 7300
Wire Wire Line
	5550 7300 5950 7300
Wire Wire Line
	5550 7400 5550 7300
Wire Wire Line
	5150 7250 5150 7300
Connection ~ 5150 7300
Wire Wire Line
	5150 7300 5550 7300
Wire Wire Line
	4750 7050 4750 6950
Wire Wire Line
	4750 6950 5150 6950
Wire Wire Line
	6350 6950 6350 7050
Wire Wire Line
	5950 7050 5950 6950
Connection ~ 5950 6950
Wire Wire Line
	5950 6950 6350 6950
Wire Wire Line
	5550 7050 5550 6950
Connection ~ 5550 6950
Wire Wire Line
	5550 6950 5950 6950
Wire Wire Line
	5550 6900 5550 6950
Wire Wire Line
	5150 7050 5150 6950
Connection ~ 5150 6950
Wire Wire Line
	5150 6950 5550 6950
$Comp
L power:+3.3V #PWR041
U 1 1 6130D9A2
P 9850 5850
F 0 "#PWR041" H 9850 5700 50  0001 C CNN
F 1 "+3.3V" V 9850 6100 50  0000 C CNN
F 2 "" H 9850 5850 50  0001 C CNN
F 3 "" H 9850 5850 50  0001 C CNN
	1    9850 5850
	-1   0    0    1   
$EndComp
Text Label 10150 5200 2    50   ~ 0
LED
NoConn ~ 5200 3750
NoConn ~ 5200 3150
NoConn ~ 5200 3050
NoConn ~ 5200 2050
NoConn ~ 5200 1950
NoConn ~ 3000 3050
NoConn ~ 3000 2950
NoConn ~ 3000 4850
NoConn ~ 3000 4950
Text Label 5600 2350 0    50   ~ 0
MISO
Text Label 5600 2450 0    50   ~ 0
MOSI
Text Label 5600 2250 0    50   ~ 0
SCK
Text Label 5600 1750 0    50   ~ 0
RESET
Text Label 5600 1850 0    50   ~ 0
D|~C
Text Label 10900 6400 0    50   ~ 0
LED
$Comp
L Device:R_Small R12
U 1 1 6134A04F
P 5400 2250
F 0 "R12" V 5400 2200 50  0000 C CNN
F 1 "1k" V 5350 2250 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 5400 2250 50  0001 C CNN
F 3 "~" H 5400 2250 50  0001 C CNN
	1    5400 2250
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R13
U 1 1 6134A4E7
P 5400 2350
F 0 "R13" V 5400 2300 50  0000 C CNN
F 1 "1k" V 5350 2350 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 5400 2350 50  0001 C CNN
F 3 "~" H 5400 2350 50  0001 C CNN
	1    5400 2350
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R14
U 1 1 6134A708
P 5400 2450
F 0 "R14" V 5400 2400 50  0000 C CNN
F 1 "1k" V 5350 2450 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 5400 2450 50  0001 C CNN
F 3 "~" H 5400 2450 50  0001 C CNN
	1    5400 2450
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R10
U 1 1 6135D455
P 5400 1750
F 0 "R10" V 5400 1700 50  0000 C CNN
F 1 "1k" V 5350 1750 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 5400 1750 50  0001 C CNN
F 3 "~" H 5400 1750 50  0001 C CNN
	1    5400 1750
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R11
U 1 1 61365D32
P 5400 1850
F 0 "R11" V 5400 1800 50  0000 C CNN
F 1 "1k" V 5350 1850 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 5400 1850 50  0001 C CNN
F 3 "~" H 5400 1850 50  0001 C CNN
	1    5400 1850
	0    1    1    0   
$EndComp
Wire Wire Line
	5600 2250 5500 2250
Wire Wire Line
	5500 1750 5600 1750
Wire Wire Line
	5500 2350 5600 2350
Wire Wire Line
	5500 2450 5600 2450
Wire Wire Line
	5500 1850 5600 1850
Wire Wire Line
	5200 2250 5300 2250
Wire Wire Line
	5200 2350 5300 2350
Wire Wire Line
	5200 2450 5300 2450
Wire Wire Line
	5300 1750 5200 1750
Wire Wire Line
	5200 1850 5300 1850
$Sheet
S 9800 1550 1100 700 
U 613A4149
F0 "sheet613A4140" 50
F1 "file612188A5.sch" 50
F2 "VM" I R 10900 1650 50 
F3 "Enable" I L 9800 1700 50 
F4 "Sense_1" I L 9800 2000 50 
F5 "Sense_2" I L 9800 2100 50 
F6 "InR" I L 9800 1800 50 
F7 "InL" I L 9800 1900 50 
F8 "GNDPW" I R 10900 2150 50 
$EndSheet
$Sheet
S 9800 2450 1100 700 
U 613A7668
F0 "sheet613A765F" 50
F1 "file612188A5.sch" 50
F2 "VM" I R 10900 2550 50 
F3 "Enable" I L 9800 2600 50 
F4 "Sense_1" I L 9800 2900 50 
F5 "Sense_2" I L 9800 3000 50 
F6 "InR" I L 9800 2700 50 
F7 "InL" I L 9800 2800 50 
F8 "GNDPW" I R 10900 3050 50 
$EndSheet
Text Label 5200 2850 0    50   ~ 0
D-
Text Label 5200 2950 0    50   ~ 0
D+
$Comp
L Device:R_Small R9
U 1 1 612B96BB
P 3100 6550
F 0 "R9" V 2904 6550 50  0000 C CNN
F 1 "1k5" V 2995 6550 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 3100 6550 50  0001 C CNN
F 3 "~" H 3100 6550 50  0001 C CNN
	1    3100 6550
	-1   0    0    1   
$EndComp
$Comp
L power:+3.3V #PWR07
U 1 1 612BA03F
P 3100 6400
F 0 "#PWR07" H 3100 6250 50  0001 C CNN
F 1 "+3.3V" V 3100 6650 50  0000 C CNN
F 2 "" H 3100 6400 50  0001 C CNN
F 3 "" H 3100 6400 50  0001 C CNN
	1    3100 6400
	1    0    0    -1  
$EndComp
Wire Wire Line
	3100 6650 3100 6750
Connection ~ 3100 6750
Wire Wire Line
	3100 6750 3000 6750
Wire Wire Line
	3100 6450 3100 6400
NoConn ~ 1300 6950
Text Label 9800 1100 2    50   ~ 0
SenseM1_1
Text Label 9800 1200 2    50   ~ 0
SenseM1_2
Text Label 9800 2000 2    50   ~ 0
SenseM2_1
Text Label 9800 2100 2    50   ~ 0
SenseM2_2
Text Label 9800 2900 2    50   ~ 0
SenseM3_1
Text Label 9800 3000 2    50   ~ 0
SenseM3_2
Text Notes 2600 3000 0    50   ~ 0
HOSC_IN\n
Text Notes 2500 4950 0    50   ~ 0
32KHz_OSC\n
Text Label 9800 800  2    50   ~ 0
Enable_M1
Text Label 9800 1700 2    50   ~ 0
Enable_M2
Text Label 9800 2600 2    50   ~ 0
Enable_M3
Text Label 2600 3450 2    50   ~ 0
SenseM1_1
Text Label 2600 3550 2    50   ~ 0
SenseM1_2
Text Label 2600 3650 2    50   ~ 0
SenseM2_1
Text Label 2600 3750 2    50   ~ 0
SenseM2_2
Text Label 2600 3850 2    50   ~ 0
SenseM3_1
Text Label 2600 3950 2    50   ~ 0
SenseM3_2
$Comp
L Device:R_Small R1
U 1 1 612D5B84
P 2800 3450
F 0 "R1" V 2800 3450 50  0000 C CNN
F 1 "100" V 2750 3450 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2800 3450 50  0001 C CNN
F 3 "~" H 2800 3450 50  0001 C CNN
	1    2800 3450
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R2
U 1 1 612D6657
P 2800 3550
F 0 "R2" V 2800 3550 50  0000 C CNN
F 1 "100" V 2750 3550 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2800 3550 50  0001 C CNN
F 3 "~" H 2800 3550 50  0001 C CNN
	1    2800 3550
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R3
U 1 1 612D6773
P 2800 3650
F 0 "R3" V 2800 3650 50  0000 C CNN
F 1 "100" V 2750 3650 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2800 3650 50  0001 C CNN
F 3 "~" H 2800 3650 50  0001 C CNN
	1    2800 3650
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R4
U 1 1 612D68CD
P 2800 3750
F 0 "R4" V 2800 3750 50  0000 C CNN
F 1 "100" V 2750 3750 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2800 3750 50  0001 C CNN
F 3 "~" H 2800 3750 50  0001 C CNN
	1    2800 3750
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R5
U 1 1 612D6AA9
P 2800 3850
F 0 "R5" V 2800 3850 50  0000 C CNN
F 1 "100" V 2750 3850 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2800 3850 50  0001 C CNN
F 3 "~" H 2800 3850 50  0001 C CNN
	1    2800 3850
	0    1    1    0   
$EndComp
$Comp
L Device:R_Small R6
U 1 1 612D6D69
P 2800 3950
F 0 "R6" V 2800 3950 50  0000 C CNN
F 1 "100" V 2750 3950 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 2800 3950 50  0001 C CNN
F 3 "~" H 2800 3950 50  0001 C CNN
	1    2800 3950
	0    1    1    0   
$EndComp
Wire Wire Line
	2700 3950 2600 3950
Wire Wire Line
	2600 3850 2700 3850
Wire Wire Line
	2700 3750 2600 3750
Wire Wire Line
	2600 3650 2700 3650
Wire Wire Line
	2700 3550 2600 3550
Wire Wire Line
	2600 3450 2700 3450
Wire Wire Line
	2900 3450 3000 3450
Wire Wire Line
	2900 3550 3000 3550
Wire Wire Line
	2900 3650 3000 3650
Wire Wire Line
	2900 3750 3000 3750
Wire Wire Line
	2900 3850 3000 3850
Wire Wire Line
	2900 3950 3000 3950
Text Label 3000 4450 2    50   ~ 0
Enable_M1
Text Label 3000 4550 2    50   ~ 0
Enable_M2
Text Label 3000 4650 2    50   ~ 0
Enable_M3
Text Label 9800 900  2    50   ~ 0
InR_M1
Text Label 9800 1000 2    50   ~ 0
InL_M1
Text Label 9800 1800 2    50   ~ 0
InR_M2
Text Label 9800 1900 2    50   ~ 0
InL_M2
Text Label 9800 2700 2    50   ~ 0
InR_M3
Text Label 9800 2800 2    50   ~ 0
InL_M3
Text Label 3000 4050 2    50   ~ 0
InR_M1
Text Label 3000 4150 2    50   ~ 0
InL_M1
Text Label 3000 4250 2    50   ~ 0
InR_M2
Text Label 3000 4350 2    50   ~ 0
InL_M2
Text Label 5200 2550 0    50   ~ 0
InR_M3
Text Label 5200 2650 0    50   ~ 0
InL_M3
$Sheet
S 7200 5000 650  1350
U 612EC4F2
F0 "DRO Signal" 50
F1 "file612EC4F1.sch" 50
F2 "VDD" I L 7200 5050 50 
F3 "VSS" I L 7200 6250 50 
F4 "OP1" I L 7200 5200 50 
F5 "OP2" I L 7200 5350 50 
F6 "OP3" I L 7200 5500 50 
F7 "OP4" I L 7200 5650 50 
F8 "OP5" I L 7200 5800 50 
F9 "OP6" I L 7200 5950 50 
F10 "OUT1" I R 7850 5200 50 
F11 "OUT2" I R 7850 5350 50 
F12 "OUT3" I R 7850 5500 50 
F13 "OUT4" I R 7850 5650 50 
F14 "OUT5" I R 7850 5800 50 
F15 "OUT6" I R 7850 5950 50 
F16 "V_GND" I R 7850 6250 50 
F17 "+1.5V" I R 7850 6100 50 
$EndSheet
$Comp
L power:+3.3V #PWR024
U 1 1 6139712A
P 7100 5000
F 0 "#PWR024" H 7100 4850 50  0001 C CNN
F 1 "+3.3V" V 7100 5250 50  0000 C CNN
F 2 "" H 7100 5000 50  0001 C CNN
F 3 "" H 7100 5000 50  0001 C CNN
	1    7100 5000
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR025
U 1 1 61397C8F
P 7100 6350
F 0 "#PWR025" H 7100 6100 50  0001 C CNN
F 1 "GNDD" H 7104 6195 50  0000 C CNN
F 2 "" H 7100 6350 50  0001 C CNN
F 3 "" H 7100 6350 50  0001 C CNN
	1    7100 6350
	1    0    0    -1  
$EndComp
Wire Wire Line
	7200 5050 7100 5050
Wire Wire Line
	7100 5050 7100 5000
Wire Wire Line
	7200 6250 7100 6250
Wire Wire Line
	7100 6250 7100 6350
Text Label 7850 5500 0    50   ~ 0
DRO_2_D
Text Label 7850 5650 0    50   ~ 0
DRO_2_CL
Text Label 7850 5800 0    50   ~ 0
DRO_3_D
Text Label 7850 5950 0    50   ~ 0
DRO_3_Cl
Text Label 5200 3850 0    50   ~ 0
DRO_1_D
Text Label 5200 3950 0    50   ~ 0
DRO_1_Cl
Text Label 5200 4050 0    50   ~ 0
DRO_2_D
Text Label 5200 4150 0    50   ~ 0
DRO_2_CL
Text Label 5200 4250 0    50   ~ 0
DRO_3_D
Text Label 5200 4350 0    50   ~ 0
DRO_3_Cl
Text Label 7200 5200 2    50   ~ 0
D1I
Text Label 7200 5350 2    50   ~ 0
D1Cl
Text Label 7200 5500 2    50   ~ 0
D2I
Text Label 7200 5650 2    50   ~ 0
D2Cl
Text Label 7200 5800 2    50   ~ 0
D3I
Text Label 7200 5950 2    50   ~ 0
D3Cl
$Comp
L Connector:Screw_Terminal_01x02 J?
U 1 1 61409956
P 4300 6600
AR Path="/612188A6/61409956" Ref="J?"  Part="1" 
AR Path="/612B3147/61409956" Ref="J?"  Part="1" 
AR Path="/612B3479/61409956" Ref="J?"  Part="1" 
AR Path="/612C4F4B/61409956" Ref="J?"  Part="1" 
AR Path="/612C50B5/61409956" Ref="J?"  Part="1" 
AR Path="/613A4149/61409956" Ref="J?"  Part="1" 
AR Path="/613A7668/61409956" Ref="J?"  Part="1" 
AR Path="/61409956" Ref="J2"  Part="1" 
F 0 "J2" H 4380 6592 50  0000 L CNN
F 1 "Screw_Terminal_01x02" H 4380 6501 50  0000 L CNN
F 2 "TerminalBlock:TerminalBlock_bornier-2_P5.08mm" H 4300 6600 50  0001 C CNN
F 3 "~" H 4300 6600 50  0001 C CNN
	1    4300 6600
	1    0    0    -1  
$EndComp
$Comp
L power:+12V #PWR09
U 1 1 6140E079
P 3700 7300
F 0 "#PWR09" H 3700 7150 50  0001 C CNN
F 1 "+12V" H 3715 7473 50  0000 C CNN
F 2 "" H 3700 7300 50  0001 C CNN
F 3 "" H 3700 7300 50  0001 C CNN
	1    3700 7300
	0    -1   -1   0   
$EndComp
$Comp
L power:GNDPWR #PWR022
U 1 1 614669FB
P 2850 7500
F 0 "#PWR022" H 2850 7300 50  0001 C CNN
F 1 "GNDPWR" H 2854 7346 50  0000 C CNN
F 2 "" H 2850 7450 50  0001 C CNN
F 3 "" H 2850 7450 50  0001 C CNN
	1    2850 7500
	1    0    0    -1  
$EndComp
Text Label 2850 7400 2    50   ~ 0
GNDPWR
$Comp
L power:GNDPWR #PWR011
U 1 1 6140E47C
P 3800 6700
F 0 "#PWR011" H 3800 6500 50  0001 C CNN
F 1 "GNDPWR" H 3804 6546 50  0000 C CNN
F 2 "" H 3800 6650 50  0001 C CNN
F 3 "" H 3800 6650 50  0001 C CNN
	1    3800 6700
	1    0    0    -1  
$EndComp
$Comp
L Nucleo_Servoheader-rescue:ILI9341_2,8"-Driver_Display U3
U 1 1 613281DC
P 10450 5400
F 0 "U3" H 10678 5421 50  0000 L CNN
F 1 "ILI9341_2,8\"" H 10678 5330 50  0000 L CNN
F 2 "Display:LCD_Display_2,8_SPI" H 10450 5500 50  0001 C CNN
F 3 "" H 10450 5500 50  0001 C CNN
	1    10450 5400
	1    0    0    -1  
$EndComp
Wire Wire Line
	10000 5850 10000 5800
Wire Wire Line
	10000 5800 10150 5800
Wire Wire Line
	9850 5850 9850 5700
Wire Wire Line
	9850 5700 10150 5700
$Comp
L Switch:SW_Push SW1
U 1 1 61345BC2
P 7500 900
F 0 "SW1" H 7500 1185 50  0000 C CNN
F 1 "SW_Push" H 7500 1094 50  0000 C CNN
F 2 "Button_Switch_THT:SW_PUSH_6mm" H 7500 1100 50  0001 C CNN
F 3 "~" H 7500 1100 50  0001 C CNN
	1    7500 900 
	1    0    0    -1  
$EndComp
$Comp
L Switch:SW_Push SW2
U 1 1 61347137
P 7500 1550
F 0 "SW2" H 7500 1835 50  0000 C CNN
F 1 "SW_Push" H 7500 1744 50  0000 C CNN
F 2 "Button_Switch_THT:SW_PUSH_6mm" H 7500 1750 50  0001 C CNN
F 3 "~" H 7500 1750 50  0001 C CNN
	1    7500 1550
	1    0    0    -1  
$EndComp
$Comp
L Switch:SW_Push SW3
U 1 1 6134753D
P 7500 2150
F 0 "SW3" H 7500 2435 50  0000 C CNN
F 1 "SW_Push" H 7500 2344 50  0000 C CNN
F 2 "Button_Switch_THT:SW_PUSH_6mm" H 7500 2350 50  0001 C CNN
F 3 "~" H 7500 2350 50  0001 C CNN
	1    7500 2150
	1    0    0    -1  
$EndComp
$Comp
L Switch:SW_Push SW4
U 1 1 613479D9
P 7500 2800
F 0 "SW4" H 7500 3085 50  0000 C CNN
F 1 "SW_Push" H 7500 2994 50  0000 C CNN
F 2 "Button_Switch_THT:SW_PUSH_6mm" H 7500 3000 50  0001 C CNN
F 3 "~" H 7500 3000 50  0001 C CNN
	1    7500 2800
	1    0    0    -1  
$EndComp
$Comp
L Switch:SW_Push SW5
U 1 1 61347EDD
P 7500 3350
F 0 "SW5" H 7500 3635 50  0000 C CNN
F 1 "SW_Push" H 7500 3544 50  0000 C CNN
F 2 "Button_Switch_THT:SW_PUSH_6mm" H 7500 3550 50  0001 C CNN
F 3 "~" H 7500 3550 50  0001 C CNN
	1    7500 3350
	1    0    0    -1  
$EndComp
$Comp
L Device:Rotary_Encoder_Switch SW6
U 1 1 6134899A
P 7500 3950
F 0 "SW6" H 7500 4317 50  0000 C CNN
F 1 "Rotary_Encoder_Switch" H 7500 4226 50  0000 C CNN
F 2 "Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm" H 7350 4110 50  0001 C CNN
F 3 "~" H 7500 4210 50  0001 C CNN
	1    7500 3950
	1    0    0    -1  
$EndComp
$Comp
L Device:C_Small C9
U 1 1 6134CF85
P 8000 750
F 0 "C9" H 8092 796 50  0000 L CNN
F 1 "100n" H 8092 705 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 8000 750 50  0001 C CNN
F 3 "~" H 8000 750 50  0001 C CNN
	1    8000 750 
	0    -1   -1   0   
$EndComp
$Comp
L Device:R_Small R16
U 1 1 6134D619
P 8000 1000
F 0 "R16" H 7900 1100 50  0000 C CNN
F 1 "10k" H 7895 1000 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 8000 1000 50  0001 C CNN
F 3 "~" H 8000 1000 50  0001 C CNN
	1    8000 1000
	0    1    1    0   
$EndComp
$Comp
L Device:C_Small C10
U 1 1 61356A9A
P 8000 1400
F 0 "C10" H 8092 1446 50  0000 L CNN
F 1 "100n" H 8092 1355 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 8000 1400 50  0001 C CNN
F 3 "~" H 8000 1400 50  0001 C CNN
	1    8000 1400
	0    -1   -1   0   
$EndComp
$Comp
L Device:R_Small R17
U 1 1 61356AA0
P 8000 1650
F 0 "R17" H 7900 1750 50  0000 C CNN
F 1 "10k" H 7895 1650 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 8000 1650 50  0001 C CNN
F 3 "~" H 8000 1650 50  0001 C CNN
	1    8000 1650
	0    1    1    0   
$EndComp
$Comp
L Device:C_Small C11
U 1 1 6135AFFA
P 8000 2000
F 0 "C11" H 8092 2046 50  0000 L CNN
F 1 "100n" H 8092 1955 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 8000 2000 50  0001 C CNN
F 3 "~" H 8000 2000 50  0001 C CNN
	1    8000 2000
	0    -1   -1   0   
$EndComp
$Comp
L Device:R_Small R18
U 1 1 6135B000
P 8000 2250
F 0 "R18" H 7900 2350 50  0000 C CNN
F 1 "10k" H 7895 2250 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 8000 2250 50  0001 C CNN
F 3 "~" H 8000 2250 50  0001 C CNN
	1    8000 2250
	0    1    1    0   
$EndComp
$Comp
L Device:C_Small C12
U 1 1 6135F3A0
P 8000 2600
F 0 "C12" H 8092 2646 50  0000 L CNN
F 1 "100n" H 8092 2555 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 8000 2600 50  0001 C CNN
F 3 "~" H 8000 2600 50  0001 C CNN
	1    8000 2600
	0    -1   -1   0   
$EndComp
$Comp
L Device:R_Small R19
U 1 1 6135F3A6
P 8000 2850
F 0 "R19" H 7900 2950 50  0000 C CNN
F 1 "10k" H 7895 2850 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 8000 2850 50  0001 C CNN
F 3 "~" H 8000 2850 50  0001 C CNN
	1    8000 2850
	0    1    1    0   
$EndComp
$Comp
L Device:C_Small C13
U 1 1 613638A0
P 8000 3200
F 0 "C13" H 8092 3246 50  0000 L CNN
F 1 "100n" H 8092 3155 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 8000 3200 50  0001 C CNN
F 3 "~" H 8000 3200 50  0001 C CNN
	1    8000 3200
	0    -1   -1   0   
$EndComp
$Comp
L Device:R_Small R20
U 1 1 613638A6
P 8000 3450
F 0 "R20" H 7900 3550 50  0000 C CNN
F 1 "10k" H 7895 3450 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 8000 3450 50  0001 C CNN
F 3 "~" H 8000 3450 50  0001 C CNN
	1    8000 3450
	0    1    1    0   
$EndComp
$Comp
L Device:C_Small C14
U 1 1 61367C86
P 8150 4050
F 0 "C14" H 8242 4096 50  0000 L CNN
F 1 "100n" H 8242 4005 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 8150 4050 50  0001 C CNN
F 3 "~" H 8150 4050 50  0001 C CNN
	1    8150 4050
	1    0    0    -1  
$EndComp
$Comp
L Device:R_Small R21
U 1 1 61367C8C
P 8050 3700
F 0 "R21" H 7950 3800 50  0000 C CNN
F 1 "10k" H 7945 3700 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 8050 3700 50  0001 C CNN
F 3 "~" H 8050 3700 50  0001 C CNN
	1    8050 3700
	-1   0    0    1   
$EndComp
$Comp
L Device:C_Small C8
U 1 1 6136C750
P 7150 4250
F 0 "C8" H 7242 4296 50  0000 L CNN
F 1 "100n" H 7242 4205 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 7150 4250 50  0001 C CNN
F 3 "~" H 7150 4250 50  0001 C CNN
	1    7150 4250
	1    0    0    -1  
$EndComp
$Comp
L Device:R_Small R15
U 1 1 6136C756
P 6650 3950
F 0 "R15" H 6550 4050 50  0000 C CNN
F 1 "10k" H 6545 3950 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 6650 3950 50  0001 C CNN
F 3 "~" H 6650 3950 50  0001 C CNN
	1    6650 3950
	0    -1   -1   0   
$EndComp
$Comp
L power:+3.3V #PWR036
U 1 1 61389EE4
P 8400 750
F 0 "#PWR036" H 8400 600 50  0001 C CNN
F 1 "+3.3V" V 8400 1000 50  0000 C CNN
F 2 "" H 8400 750 50  0001 C CNN
F 3 "" H 8400 750 50  0001 C CNN
	1    8400 750 
	0    1    1    0   
$EndComp
Wire Wire Line
	8100 3450 8250 3450
Wire Wire Line
	8250 750  8400 750 
Wire Wire Line
	8100 1000 8250 1000
Connection ~ 8250 1000
Wire Wire Line
	8250 1000 8250 750 
Wire Wire Line
	8100 1650 8250 1650
Connection ~ 8250 1650
Wire Wire Line
	8100 2250 8250 2250
Connection ~ 8250 2250
Wire Wire Line
	8100 2850 8250 2850
Connection ~ 8250 2850
Wire Wire Line
	7900 3450 7800 3450
Wire Wire Line
	7800 3450 7800 3350
Wire Wire Line
	7800 3200 7900 3200
Wire Wire Line
	7900 2850 7800 2850
Wire Wire Line
	7800 2850 7800 2800
Wire Wire Line
	7800 2600 7900 2600
Wire Wire Line
	7900 2250 7800 2250
Wire Wire Line
	7800 2250 7800 2150
Wire Wire Line
	7800 2000 7900 2000
Wire Wire Line
	7900 1650 7800 1650
Wire Wire Line
	7800 1650 7800 1550
Wire Wire Line
	7800 1400 7900 1400
Wire Wire Line
	7900 1000 7800 1000
Wire Wire Line
	7800 1000 7800 900 
Wire Wire Line
	7800 750  7900 750 
Wire Wire Line
	7700 900  7800 900 
Connection ~ 7800 900 
Wire Wire Line
	7800 900  7800 750 
Wire Wire Line
	7700 1550 7800 1550
Connection ~ 7800 1550
Wire Wire Line
	7800 1550 7800 1400
Wire Wire Line
	7700 2150 7800 2150
Connection ~ 7800 2150
Wire Wire Line
	7800 2150 7800 2000
Wire Wire Line
	7700 2800 7800 2800
Connection ~ 7800 2800
Wire Wire Line
	7800 2800 7800 2600
Wire Wire Line
	7700 3350 7800 3350
Connection ~ 7800 3350
Wire Wire Line
	7800 3350 7800 3200
$Comp
L power:GNDD #PWR031
U 1 1 61401075
P 7300 3350
F 0 "#PWR031" H 7300 3100 50  0001 C CNN
F 1 "GNDD" H 7304 3195 50  0000 C CNN
F 2 "" H 7300 3350 50  0001 C CNN
F 3 "" H 7300 3350 50  0001 C CNN
	1    7300 3350
	0    1    1    0   
$EndComp
$Comp
L power:GNDD #PWR030
U 1 1 61401754
P 7300 2800
F 0 "#PWR030" H 7300 2550 50  0001 C CNN
F 1 "GNDD" H 7304 2645 50  0000 C CNN
F 2 "" H 7300 2800 50  0001 C CNN
F 3 "" H 7300 2800 50  0001 C CNN
	1    7300 2800
	0    1    1    0   
$EndComp
$Comp
L power:GNDD #PWR029
U 1 1 61401B59
P 7300 2150
F 0 "#PWR029" H 7300 1900 50  0001 C CNN
F 1 "GNDD" H 7304 1995 50  0000 C CNN
F 2 "" H 7300 2150 50  0001 C CNN
F 3 "" H 7300 2150 50  0001 C CNN
	1    7300 2150
	0    1    1    0   
$EndComp
$Comp
L power:GNDD #PWR028
U 1 1 61402011
P 7300 1550
F 0 "#PWR028" H 7300 1300 50  0001 C CNN
F 1 "GNDD" H 7304 1395 50  0000 C CNN
F 2 "" H 7300 1550 50  0001 C CNN
F 3 "" H 7300 1550 50  0001 C CNN
	1    7300 1550
	0    1    1    0   
$EndComp
$Comp
L power:GNDD #PWR027
U 1 1 6140218F
P 7300 900
F 0 "#PWR027" H 7300 650 50  0001 C CNN
F 1 "GNDD" H 7304 745 50  0000 C CNN
F 2 "" H 7300 900 50  0001 C CNN
F 3 "" H 7300 900 50  0001 C CNN
	1    7300 900 
	0    1    1    0   
$EndComp
Wire Wire Line
	8050 3600 8050 3550
Wire Wire Line
	8050 3550 8250 3550
Wire Wire Line
	8250 3450 8250 3550
Connection ~ 8250 3450
Wire Wire Line
	8050 3800 8050 3850
Wire Wire Line
	8150 4200 8150 4150
Wire Wire Line
	7800 3850 8050 3850
$Comp
L power:GNDD #PWR032
U 1 1 6142C1DE
P 7900 4200
F 0 "#PWR032" H 7900 3950 50  0001 C CNN
F 1 "GNDD" H 7904 4045 50  0000 C CNN
F 2 "" H 7900 4200 50  0001 C CNN
F 3 "" H 7900 4200 50  0001 C CNN
	1    7900 4200
	1    0    0    -1  
$EndComp
Wire Wire Line
	7900 4200 7900 4050
Wire Wire Line
	7900 4050 7800 4050
Wire Wire Line
	8250 1000 8250 1650
Wire Wire Line
	8250 1650 8250 2250
Wire Wire Line
	8250 2250 8250 2850
Wire Wire Line
	8250 2850 8250 3450
$Comp
L power:GNDD #PWR033
U 1 1 61369B6E
P 8150 4200
F 0 "#PWR033" H 8150 3950 50  0001 C CNN
F 1 "GNDD" H 8154 4045 50  0000 C CNN
F 2 "" H 8150 4200 50  0001 C CNN
F 3 "" H 8150 4200 50  0001 C CNN
	1    8150 4200
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR034
U 1 1 61369F86
P 8250 550
F 0 "#PWR034" H 8250 300 50  0001 C CNN
F 1 "GNDD" H 8254 395 50  0000 C CNN
F 2 "" H 8250 550 50  0001 C CNN
F 3 "" H 8250 550 50  0001 C CNN
	1    8250 550 
	0    -1   -1   0   
$EndComp
Wire Wire Line
	8250 550  8150 550 
Wire Wire Line
	8150 550  8150 750 
Wire Wire Line
	8150 3200 8100 3200
Wire Wire Line
	8100 2600 8150 2600
Connection ~ 8150 2600
Wire Wire Line
	8150 2600 8150 3200
Wire Wire Line
	8100 2000 8150 2000
Connection ~ 8150 2000
Wire Wire Line
	8150 2000 8150 2600
Wire Wire Line
	8100 1400 8150 1400
Connection ~ 8150 1400
Wire Wire Line
	8150 1400 8150 2000
Wire Wire Line
	8100 750  8150 750 
Connection ~ 8150 750 
Wire Wire Line
	8150 750  8150 1400
$Comp
L power:+3.3V #PWR021
U 1 1 61394FC7
P 6500 3950
F 0 "#PWR021" H 6500 3800 50  0001 C CNN
F 1 "+3.3V" V 6500 4200 50  0000 C CNN
F 2 "" H 6500 3950 50  0001 C CNN
F 3 "" H 6500 3950 50  0001 C CNN
	1    6500 3950
	0    -1   -1   0   
$EndComp
$Comp
L Device:C_Small C7
U 1 1 61395F15
P 6850 4250
F 0 "C7" H 6942 4296 50  0000 L CNN
F 1 "100n" H 6942 4205 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 6850 4250 50  0001 C CNN
F 3 "~" H 6850 4250 50  0001 C CNN
	1    6850 4250
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR026
U 1 1 61396310
P 7150 4350
F 0 "#PWR026" H 7150 4100 50  0001 C CNN
F 1 "GNDD" H 7154 4195 50  0000 C CNN
F 2 "" H 7150 4350 50  0001 C CNN
F 3 "" H 7150 4350 50  0001 C CNN
	1    7150 4350
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR023
U 1 1 613968C1
P 6850 4350
F 0 "#PWR023" H 6850 4100 50  0001 C CNN
F 1 "GNDD" H 6854 4195 50  0000 C CNN
F 2 "" H 6850 4350 50  0001 C CNN
F 3 "" H 6850 4350 50  0001 C CNN
	1    6850 4350
	1    0    0    -1  
$EndComp
Wire Wire Line
	6500 3950 6550 3950
Wire Wire Line
	6750 3950 7200 3950
Wire Wire Line
	6700 3850 6850 3850
Wire Wire Line
	6700 4050 7150 4050
Wire Wire Line
	7150 4150 7150 4050
Connection ~ 7150 4050
Wire Wire Line
	7150 4050 7200 4050
Wire Wire Line
	6850 4150 6850 3850
Connection ~ 6850 3850
Wire Wire Line
	6850 3850 7200 3850
Text Label 6700 3850 0    50   ~ 0
ChanA
Text Label 6700 4050 0    50   ~ 0
ChanB
Text Label 7800 900  0    50   ~ 0
SW1
Text Label 7800 1550 0    50   ~ 0
SW2
Text Label 7800 2150 0    50   ~ 0
SW3
Text Label 7800 2800 0    50   ~ 0
SW4
Text Label 7800 3350 0    50   ~ 0
SW5
Text Label 5200 4450 0    50   ~ 0
SW1
Text Label 3000 3250 2    50   ~ 0
SW2
Text Label 5200 4650 0    50   ~ 0
SW3
Text Label 5200 4750 0    50   ~ 0
SW4
Text Label 5200 4850 0    50   ~ 0
SW5
Text Label 5200 2750 0    50   ~ 0
ChanA
Text Label 5200 3250 0    50   ~ 0
ChanB
Wire Wire Line
	8150 3950 8150 3850
Wire Wire Line
	8150 3850 8050 3850
Connection ~ 8050 3850
Text Label 7850 3850 0    50   ~ 0
SW6
Text Label 5200 4950 0    50   ~ 0
SW6
$Comp
L Nucleo_Servoheader-rescue:NUCLEO64-F303RE-MCU_Module U2
U 1 1 6138E382
P 4100 3350
F 0 "U2" H 4100 5531 50  0000 C CNN
F 1 "NUCLEO64-F303RE" H 4100 5440 50  0000 C CNN
F 2 "Module:ST_Morpho_Connector_64_STLink" H 4650 1450 50  0001 L CNN
F 3 "http://www.st.com/st-web-ui/static/active/en/resource/technical/document/data_brief/DM00105918.pdf" H 3200 1950 50  0001 C CNN
	1    4100 3350
	1    0    0    -1  
$EndComp
$Comp
L Power_Protection:USB6B1 U1
U 1 1 612A0D56
P 2150 6800
F 0 "U1" H 2150 7281 50  0000 C CNN
F 1 "USB6B1" H 2150 7190 50  0000 C CNN
F 2 "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm" H 2150 6800 50  0001 C CNN
F 3 "http://www.st.com/content/ccc/resource/technical/document/datasheet/3e/ec/b2/54/b2/76/47/90/CD00001361.pdf/files/CD00001361.pdf/jcr:content/translations/en.CD00001361.pdf" H 1200 6700 50  0001 C CNN
	1    2150 6800
	1    0    0    -1  
$EndComp
Wire Wire Line
	1600 6850 1600 6700
Wire Wire Line
	1600 6700 1750 6700
Wire Wire Line
	1300 6850 1600 6850
Wire Wire Line
	1650 6750 1650 6900
Wire Wire Line
	1650 6900 1750 6900
Wire Wire Line
	1300 6750 1650 6750
Wire Wire Line
	2550 6700 2650 6700
Wire Wire Line
	2650 6700 2650 6900
Wire Wire Line
	2650 6900 2700 6900
Wire Wire Line
	2550 6900 2600 6900
Wire Wire Line
	2600 6900 2600 6800
Wire Wire Line
	2600 6800 2700 6800
Wire Wire Line
	2700 6800 2700 6750
NoConn ~ 5200 4550
NoConn ~ 3000 4750
NoConn ~ 5200 3450
NoConn ~ 5200 3550
NoConn ~ 5200 3650
NoConn ~ 5200 2150
NoConn ~ 4100 1350
NoConn ~ 4200 1350
NoConn ~ 3700 1350
NoConn ~ 3600 1350
NoConn ~ 3500 1350
NoConn ~ 3000 1950
NoConn ~ 3000 1850
$Sheet
S 550  5900 500  200 
U 61FD1D98
F0 "Mounting" 50
F1 "file61FD1D97.sch" 50
$EndSheet
$Sheet
S 8500 5000 550  1350
U 61F656A9
F0 "5V_Encoder " 50
F1 "file61F656A8.sch" 50
F2 "In8" I L 8500 6200 50 
F3 "In7" I L 8500 6050 50 
F4 "In6" I L 8500 5900 50 
F5 "In5" I L 8500 5750 50 
F6 "In4" I L 8500 5600 50 
F7 "In3" I L 8500 5450 50 
F8 "In2" I L 8500 5300 50 
F9 "In1" I L 8500 5150 50 
F10 "Out1" I R 9050 5150 50 
F11 "Out2" I R 9050 5300 50 
F12 "Out3" I R 9050 5450 50 
F13 "Out4" I R 9050 5600 50 
F14 "Out5" I R 9050 5750 50 
F15 "Out6" I R 9050 5900 50 
F16 "Out7" I R 9050 6050 50 
F17 "Out8" I R 9050 6200 50 
F18 "3,3V" I L 8500 5050 50 
F19 "5V" I R 9050 5050 50 
F20 "GND" I L 8500 6300 50 
$EndSheet
Text Label 8500 5150 2    50   ~ 0
D1I
Text Label 8500 5300 2    50   ~ 0
D1Cl
Text Label 8500 5450 2    50   ~ 0
D2I
Text Label 8500 5600 2    50   ~ 0
D2Cl
Text Label 8500 5750 2    50   ~ 0
D3I
Text Label 8500 5900 2    50   ~ 0
D3Cl
NoConn ~ 8500 6050
NoConn ~ 8500 6200
Text Label 9050 5150 0    50   ~ 0
DRO_1_D
Text Label 9050 5300 0    50   ~ 0
DRO_1_Cl
Text Label 9050 5450 0    50   ~ 0
DRO_2_D
Text Label 9050 5600 0    50   ~ 0
DRO_2_CL
Text Label 9050 5750 0    50   ~ 0
DRO_3_D
Text Label 9050 5900 0    50   ~ 0
DRO_3_Cl
NoConn ~ 9050 6050
NoConn ~ 9050 6200
$Comp
L power:GNDD #PWR035
U 1 1 61FEA81E
P 8350 6400
F 0 "#PWR035" H 8350 6150 50  0001 C CNN
F 1 "GNDD" H 8354 6245 50  0000 C CNN
F 2 "" H 8350 6400 50  0001 C CNN
F 3 "" H 8350 6400 50  0001 C CNN
	1    8350 6400
	1    0    0    -1  
$EndComp
$Comp
L power:+3.3V #PWR037
U 1 1 61FEAD32
P 8400 5000
F 0 "#PWR037" H 8400 4850 50  0001 C CNN
F 1 "+3.3V" V 8400 5250 50  0000 C CNN
F 2 "" H 8400 5000 50  0001 C CNN
F 3 "" H 8400 5000 50  0001 C CNN
	1    8400 5000
	1    0    0    -1  
$EndComp
$Comp
L power:+5V #PWR039
U 1 1 61FEB975
P 9250 5050
F 0 "#PWR039" H 9250 4900 50  0001 C CNN
F 1 "+5V" V 9250 5250 50  0000 C CNN
F 2 "" H 9250 5050 50  0001 C CNN
F 3 "" H 9250 5050 50  0001 C CNN
	1    9250 5050
	1    0    0    -1  
$EndComp
Wire Wire Line
	9050 5050 9250 5050
Wire Wire Line
	8400 5000 8400 5050
Wire Wire Line
	8400 5050 8500 5050
Wire Wire Line
	8500 6300 8350 6300
Wire Wire Line
	8350 6300 8350 6400
$Sheet
S 1850 5800 500  350 
U 6206FC77
F0 "Stepdown" 50
F1 "file6206FC76.sch" 50
F2 "Vin" I L 1850 5850 50 
F3 "+12V" I R 2350 5850 50 
F4 "GNDpower" I L 1850 6100 50 
$EndSheet
$Comp
L power:GNDPWR #PWR04
U 1 1 6207B80E
P 1750 6200
F 0 "#PWR04" H 1750 6000 50  0001 C CNN
F 1 "GNDPWR" H 1754 6046 50  0000 C CNN
F 2 "" H 1750 6150 50  0001 C CNN
F 3 "" H 1750 6150 50  0001 C CNN
	1    1750 6200
	1    0    0    -1  
$EndComp
$Comp
L power:+12V #PWR06
U 1 1 6207BF7B
P 2600 5800
F 0 "#PWR06" H 2600 5650 50  0001 C CNN
F 1 "+12V" H 2615 5973 50  0000 C CNN
F 2 "" H 2600 5800 50  0001 C CNN
F 3 "" H 2600 5800 50  0001 C CNN
	1    2600 5800
	1    0    0    -1  
$EndComp
$Comp
L power:VPP #PWR03
U 1 1 620A66D9
P 1650 5850
F 0 "#PWR03" H 1650 5700 50  0001 C CNN
F 1 "VPP" H 1665 6023 50  0000 C CNN
F 2 "" H 1650 5850 50  0001 C CNN
F 3 "" H 1650 5850 50  0001 C CNN
	1    1650 5850
	1    0    0    -1  
$EndComp
$Comp
L power:VPP #PWR013
U 1 1 620A6AD6
P 4200 7300
F 0 "#PWR013" H 4200 7150 50  0001 C CNN
F 1 "VPP" H 4215 7473 50  0000 C CNN
F 2 "" H 4200 7300 50  0001 C CNN
F 3 "" H 4200 7300 50  0001 C CNN
	1    4200 7300
	0    1    1    0   
$EndComp
$Comp
L Jumper:Jumper_2_Bridged JP1
U 1 1 620A6EF5
P 3950 7300
F 0 "JP1" H 3950 7495 50  0000 C CNN
F 1 "Jumper_2_Bridged" H 3950 7404 50  0000 C CNN
F 2 "Jumper:SolderJumper-2_P1.3mm_Bridged2Bar_Pad1.0x1.5mm" H 3950 7300 50  0001 C CNN
F 3 "~" H 3950 7300 50  0001 C CNN
	1    3950 7300
	1    0    0    -1  
$EndComp
Wire Wire Line
	4200 7300 4150 7300
Wire Wire Line
	3750 7300 3700 7300
Wire Wire Line
	2350 5850 2600 5850
Wire Wire Line
	2600 5850 2600 5800
Wire Wire Line
	1850 6100 1750 6100
Wire Wire Line
	1650 5850 1850 5850
Wire Wire Line
	4100 6600 4050 6600
Wire Wire Line
	4050 6600 4050 6450
Wire Wire Line
	4050 6450 4200 6450
$Comp
L power:GNDD #PWR020
U 1 1 613EDD36
P 5750 6200
F 0 "#PWR020" H 5750 5950 50  0001 C CNN
F 1 "GNDD" H 5754 6045 50  0000 C CNN
F 2 "" H 5750 6200 50  0001 C CNN
F 3 "" H 5750 6200 50  0001 C CNN
	1    5750 6200
	1    0    0    -1  
$EndComp
Wire Wire Line
	3800 6700 4100 6700
Wire Wire Line
	2850 7400 2850 7500
Wire Wire Line
	5150 6250 5150 6200
Wire Wire Line
	1750 6100 1750 6200
Wire Wire Line
	11000 3100 11000 3050
Wire Wire Line
	11000 1250 10900 1250
Wire Wire Line
	10900 2150 11000 2150
Connection ~ 11000 2150
Wire Wire Line
	11000 2150 11000 1250
Wire Wire Line
	10900 3050 11000 3050
Connection ~ 11000 3050
Wire Wire Line
	11000 3050 11000 2150
$Sheet
S 9800 650  1100 700 
U 612188A6
F0 "Endstufe" 50
F1 "file612188A5.sch" 50
F2 "VM" I R 10900 750 50 
F3 "Enable" I L 9800 800 50 
F4 "Sense_1" I L 9800 1100 50 
F5 "Sense_2" I L 9800 1200 50 
F6 "InR" I L 9800 900 50 
F7 "InL" I L 9800 1000 50 
F8 "GNDPW" I R 10900 1250 50 
$EndSheet
Text Label 7850 5350 0    50   ~ 0
DRO_1_Cl
Text Label 7850 5200 0    50   ~ 0
DRO_1_D
Text Label 7850 6100 0    50   ~ 0
+1,5V
Text Label 9800 3550 2    50   ~ 0
+1,5V
$Comp
L power:+5V #PWR042
U 1 1 6216D405
P 9800 3850
F 0 "#PWR042" H 9800 3700 50  0001 C CNN
F 1 "+5V" V 9800 4050 50  0000 C CNN
F 2 "" H 9800 3850 50  0001 C CNN
F 3 "" H 9800 3850 50  0001 C CNN
	1    9800 3850
	0    -1   -1   0   
$EndComp
$Comp
L power:+3.3V #PWR038
U 1 1 6216CAA8
P 9800 3700
F 0 "#PWR038" H 9800 3550 50  0001 C CNN
F 1 "+3.3V" V 9800 3950 50  0000 C CNN
F 2 "" H 9800 3700 50  0001 C CNN
F 3 "" H 9800 3700 50  0001 C CNN
	1    9800 3700
	0    -1   -1   0   
$EndComp
$Sheet
S 9800 3450 700  500 
U 62103A37
F0 "Voltage_select" 50
F1 "file62103A36.sch" 50
F2 "V-DRO_1" I R 10500 3850 50 
F3 "V-DR_2" I R 10500 3700 50 
F4 "V-DRO_3" I R 10500 3550 50 
F5 "1,5V" I L 9800 3550 50 
F6 "3,3V" I L 9800 3700 50 
F7 "5V" I L 9800 3850 50 
$EndSheet
Wire Wire Line
	10950 4300 11050 4300
Wire Wire Line
	10400 4300 10500 4300
Wire Wire Line
	9850 4300 9950 4300
Wire Wire Line
	10500 4600 10400 4600
Wire Wire Line
	9850 4600 9950 4600
Wire Wire Line
	11050 4600 10950 4600
$Comp
L power:GNDD #PWR046
U 1 1 613C0925
P 11050 4600
F 0 "#PWR046" H 11050 4350 50  0001 C CNN
F 1 "GNDD" H 11054 4445 50  0000 C CNN
F 2 "" H 11050 4600 50  0001 C CNN
F 3 "" H 11050 4600 50  0001 C CNN
	1    11050 4600
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR044
U 1 1 613C0610
P 10500 4600
F 0 "#PWR044" H 10500 4350 50  0001 C CNN
F 1 "GNDD" H 10504 4445 50  0000 C CNN
F 2 "" H 10500 4600 50  0001 C CNN
F 3 "" H 10500 4600 50  0001 C CNN
	1    10500 4600
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR040
U 1 1 613C00FB
P 9950 4600
F 0 "#PWR040" H 9950 4350 50  0001 C CNN
F 1 "GNDD" H 9954 4445 50  0000 C CNN
F 2 "" H 9950 4600 50  0001 C CNN
F 3 "" H 9950 4600 50  0001 C CNN
	1    9950 4600
	1    0    0    -1  
$EndComp
Text Label 10950 4500 0    50   ~ 0
D3Cl
Text Label 10950 4400 0    50   ~ 0
D3I
Text Label 10400 4500 0    50   ~ 0
D2Cl
Text Label 10400 4400 0    50   ~ 0
D2I
Text Label 9850 4500 0    50   ~ 0
D1Cl
Text Label 9850 4400 0    50   ~ 0
D1I
$Comp
L Connector:Conn_01x04_Male J5
U 1 1 613AD4B6
P 10750 4400
F 0 "J5" H 10850 4150 50  0000 C CNN
F 1 "Conn_01x04_Male" V 10700 4400 50  0000 C CNN
F 2 "Connector_JST:JST_EH_B4B-EH-A_1x04_P2.50mm_Vertical" H 10750 4400 50  0001 C CNN
F 3 "~" H 10750 4400 50  0001 C CNN
	1    10750 4400
	1    0    0    -1  
$EndComp
$Comp
L Connector:Conn_01x04_Male J4
U 1 1 613ACE63
P 10200 4400
F 0 "J4" H 10300 4150 50  0000 C CNN
F 1 "Conn_01x04_Male" V 10150 4400 50  0000 C CNN
F 2 "Connector_JST:JST_EH_B4B-EH-A_1x04_P2.50mm_Vertical" H 10200 4400 50  0001 C CNN
F 3 "~" H 10200 4400 50  0001 C CNN
	1    10200 4400
	1    0    0    -1  
$EndComp
$Comp
L Connector:Conn_01x04_Male J3
U 1 1 613AAFA2
P 9650 4400
F 0 "J3" H 9750 4150 50  0000 C CNN
F 1 "Conn_01x04_Male" V 9600 4400 50  0000 C CNN
F 2 "Connector_JST:JST_EH_B4B-EH-A_1x04_P2.50mm_Vertical" H 9650 4400 50  0001 C CNN
F 3 "~" H 9650 4400 50  0001 C CNN
	1    9650 4400
	1    0    0    -1  
$EndComp
Wire Wire Line
	9950 4300 9950 4050
Wire Wire Line
	9950 4050 10550 4050
Wire Wire Line
	10550 4050 10550 3850
Wire Wire Line
	10550 3850 10500 3850
Wire Wire Line
	10500 4300 10500 4100
Wire Wire Line
	10500 4100 10600 4100
Wire Wire Line
	10600 4100 10600 3700
Wire Wire Line
	10600 3700 10500 3700
Wire Wire Line
	10500 3550 11050 3550
Wire Wire Line
	11050 3550 11050 4300
$Comp
L power:GNDPWR #PWR017
U 1 1 6217C008
P 5150 6250
F 0 "#PWR017" H 5150 6050 50  0001 C CNN
F 1 "GNDPWR" H 5154 6096 50  0000 C CNN
F 2 "" H 5150 6200 50  0001 C CNN
F 3 "" H 5150 6200 50  0001 C CNN
	1    5150 6250
	1    0    0    -1  
$EndComp
Wire Wire Line
	5150 6200 5450 6200
$Comp
L power:GNDA #PWR0105
U 1 1 62E7C70A
P 5450 6200
F 0 "#PWR0105" H 5450 5950 50  0001 C CNN
F 1 "GNDA" H 5455 6027 50  0000 C CNN
F 2 "" H 5450 6200 50  0001 C CNN
F 3 "" H 5450 6200 50  0001 C CNN
	1    5450 6200
	1    0    0    -1  
$EndComp
Connection ~ 5450 6200
Wire Wire Line
	5450 6200 5750 6200
$EndSCHEMATC

EESchema Schematic File Version 4
EELAYER 30 0
EELAYER END
$Descr A4 11693 8268
encoding utf-8
Sheet 7 9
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
L Regulator_Switching:LM2596S-12 U7
U 1 1 62072147
P 5650 3150
F 0 "U7" H 5650 3517 50  0000 C CNN
F 1 "LM2596S-12" H 5650 3426 50  0000 C CNN
F 2 "Package_TO_SOT_SMD:TO-263-5_TabPin3" H 5700 2900 50  0001 L CIN
F 3 "http://www.ti.com/lit/ds/symlink/lm2596.pdf" H 5650 3150 50  0001 C CNN
	1    5650 3150
	1    0    0    -1  
$EndComp
$Comp
L Device:L_Core_Iron_Small L1
U 1 1 62072B84
P 6700 3250
F 0 "L1" V 6519 3250 50  0000 C CNN
F 1 "150µH" V 6610 3250 50  0000 C CNN
F 2 "Inductor_SMD:L_12x12mm_H8mm" H 6700 3250 50  0001 C CNN
F 3 "~" H 6700 3250 50  0001 C CNN
	1    6700 3250
	0    1    1    0   
$EndComp
$Comp
L Device:D_Schottky_Small D8
U 1 1 62073DA9
P 6350 3400
F 0 "D8" V 6304 3470 50  0000 L CNN
F 1 "D_Schottky_Small" V 6395 3470 50  0000 L CNN
F 2 "Diode_SMD:D_SOD-123" V 6350 3400 50  0001 C CNN
F 3 "~" V 6350 3400 50  0001 C CNN
	1    6350 3400
	0    1    1    0   
$EndComp
$Comp
L Device:CP_Small C43
U 1 1 6207468E
P 7250 3450
F 0 "C43" H 7338 3496 50  0000 L CNN
F 1 "220µ" H 7338 3405 50  0000 L CNN
F 2 "Capacitor_SMD:CP_Elec_10x10.5" H 7250 3450 50  0001 C CNN
F 3 "~" H 7250 3450 50  0001 C CNN
	1    7250 3450
	1    0    0    -1  
$EndComp
Wire Wire Line
	7250 3550 7250 3650
Wire Wire Line
	7250 3650 6350 3650
Wire Wire Line
	4250 3650 4250 3450
Wire Wire Line
	4600 3450 4600 3650
Connection ~ 4600 3650
Wire Wire Line
	4600 3650 4250 3650
Wire Wire Line
	5650 3450 5650 3650
Connection ~ 5650 3650
Wire Wire Line
	5650 3650 5150 3650
Wire Wire Line
	5150 3250 5150 3650
Connection ~ 5150 3650
Wire Wire Line
	5150 3650 4600 3650
Wire Wire Line
	6350 3500 6350 3650
Connection ~ 6350 3650
Wire Wire Line
	6350 3650 5650 3650
Wire Wire Line
	6600 3250 6350 3250
Wire Wire Line
	6350 3300 6350 3250
Connection ~ 6350 3250
Wire Wire Line
	6350 3250 6150 3250
Wire Wire Line
	7250 3350 7250 3250
Wire Wire Line
	7250 3050 6150 3050
Wire Wire Line
	6800 3250 7250 3250
Connection ~ 7250 3250
Wire Wire Line
	7250 3250 7250 3050
Wire Wire Line
	4250 3250 4250 3050
Wire Wire Line
	4250 3050 4600 3050
Wire Wire Line
	4600 3250 4600 3050
Connection ~ 4600 3050
Wire Wire Line
	4600 3050 5150 3050
Text HLabel 4100 3050 0    50   Input ~ 0
Vin
Text HLabel 4100 3650 0    50   Input ~ 0
GNDpower
Text HLabel 7350 3050 2    50   Input ~ 0
+12V
Wire Wire Line
	7350 3050 7250 3050
Connection ~ 7250 3050
Wire Wire Line
	4100 3650 4250 3650
Connection ~ 4250 3650
Wire Wire Line
	4100 3050 4250 3050
Connection ~ 4250 3050
$EndSCHEMATC

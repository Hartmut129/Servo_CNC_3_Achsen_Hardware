EESchema Schematic File Version 4
EELAYER 30 0
EELAYER END
$Descr A4 11693 8268
encoding utf-8
Sheet 6 9
Title ""
Date ""
Rev ""
Comp ""
Comment1 ""
Comment2 ""
Comment3 ""
Comment4 ""
$EndDescr
Wire Wire Line
	5850 3000 5650 3000
Wire Wire Line
	5650 3000 5650 3200
Wire Wire Line
	5350 3000 5450 3000
Wire Wire Line
	5450 3000 5450 3200
Text Label 5350 3000 0    50   ~ 0
3,3V
Text Label 5850 3000 2    50   ~ 0
5V
Wire Wire Line
	5550 4650 5550 4600
Text HLabel 5950 4300 2    50   Input ~ 0
In8
Text HLabel 5950 4200 2    50   Input ~ 0
In7
Text HLabel 5950 4100 2    50   Input ~ 0
In6
Text HLabel 5950 4000 2    50   Input ~ 0
In5
Text HLabel 5950 3900 2    50   Input ~ 0
In4
Text HLabel 5950 3800 2    50   Input ~ 0
In3
Text HLabel 5950 3700 2    50   Input ~ 0
In2
Text HLabel 5950 3600 2    50   Input ~ 0
In1
$Comp
L Logic_LevelTranslator:TXS0108EPW U6
U 1 1 61F7D684
P 5550 3900
F 0 "U6" H 5300 3250 50  0000 C CNN
F 1 "TXS0108EPW" H 5550 2900 50  0000 C CNN
F 2 "Package_SO:TSSOP-20_4.4x6.5mm_P0.65mm" H 5550 3150 50  0001 C CNN
F 3 "www.ti.com/lit/ds/symlink/txs0108e.pdf" H 5550 3800 50  0001 C CNN
	1    5550 3900
	1    0    0    -1  
$EndComp
Text HLabel 5150 3600 0    50   Input ~ 0
Out1
Text HLabel 5150 3700 0    50   Input ~ 0
Out2
Text HLabel 5150 3800 0    50   Input ~ 0
Out3
Text HLabel 5150 3900 0    50   Input ~ 0
Out4
Text HLabel 5150 4000 0    50   Input ~ 0
Out5
Text HLabel 5150 4100 0    50   Input ~ 0
Out6
Text HLabel 5150 4200 0    50   Input ~ 0
Out7
Text HLabel 5150 4300 0    50   Input ~ 0
Out8
Text HLabel 5350 3000 0    50   Input ~ 0
3,3V
Text HLabel 5850 3000 2    50   Input ~ 0
5V
Text HLabel 4850 4650 1    50   Input ~ 0
GND
$Comp
L Device:R_Small R66
U 1 1 61FE52D7
P 4650 3250
F 0 "R66" H 4709 3296 50  0000 L CNN
F 1 "10k" H 4709 3205 50  0000 L CNN
F 2 "Resistor_SMD:R_0603_1608Metric" H 4650 3250 50  0001 C CNN
F 3 "~" H 4650 3250 50  0001 C CNN
	1    4650 3250
	1    0    0    -1  
$EndComp
$Comp
L Device:C_Small C40
U 1 1 61FE5B4F
P 4650 3650
F 0 "C40" H 5050 3600 50  0000 R CNN
F 1 "100n" H 5050 3700 50  0000 R CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 4650 3650 50  0001 C CNN
F 3 "~" H 4650 3650 50  0001 C CNN
	1    4650 3650
	-1   0    0    1   
$EndComp
Wire Wire Line
	4650 3550 4650 3500
Wire Wire Line
	5150 3500 4650 3500
Connection ~ 4650 3500
Wire Wire Line
	4650 3500 4650 3350
Wire Wire Line
	4650 3000 4650 3150
Text Label 4650 3000 1    50   ~ 0
3,3V
Wire Wire Line
	5550 4650 4650 4650
Wire Wire Line
	4650 3750 4650 4650
$Comp
L Device:C_Small C41
U 1 1 620E1931
P 6450 4700
F 0 "C41" H 6850 4650 50  0000 R CNN
F 1 "100n" H 6850 4750 50  0000 R CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 6450 4700 50  0001 C CNN
F 3 "~" H 6450 4700 50  0001 C CNN
	1    6450 4700
	-1   0    0    1   
$EndComp
$Comp
L Device:C_Small C42
U 1 1 620E1DF4
P 7150 4700
F 0 "C42" H 7550 4650 50  0000 R CNN
F 1 "100n" H 7550 4750 50  0000 R CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 7150 4700 50  0001 C CNN
F 3 "~" H 7150 4700 50  0001 C CNN
	1    7150 4700
	-1   0    0    1   
$EndComp
Text HLabel 6450 4800 3    50   Input ~ 0
GND
Text HLabel 7150 4800 3    50   Input ~ 0
GND
Text Label 6450 4600 1    50   ~ 0
3,3V
Text Label 7150 4600 1    50   ~ 0
5V
$EndSCHEMATC

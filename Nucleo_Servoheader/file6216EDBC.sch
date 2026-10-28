EESchema Schematic File Version 4
EELAYER 30 0
EELAYER END
$Descr A4 11693 8268
encoding utf-8
Sheet 9 10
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
L Connector:Conn_01x04_Male J?
U 1 1 62172AF0
P 4650 3700
AR Path="/62172AF0" Ref="J?"  Part="1" 
AR Path="/6216EDBD/62172AF0" Ref="J?"  Part="1" 
F 0 "J?" H 4750 3450 50  0000 C CNN
F 1 "Conn_01x04_Male" V 4600 3700 50  0000 C CNN
F 2 "Connector_JST:JST_EH_B4B-EH-A_1x04_P2.50mm_Vertical" H 4650 3700 50  0001 C CNN
F 3 "~" H 4650 3700 50  0001 C CNN
	1    4650 3700
	1    0    0    -1  
$EndComp
$Comp
L Connector:Conn_01x04_Male J?
U 1 1 62172AF6
P 5350 3700
AR Path="/62172AF6" Ref="J?"  Part="1" 
AR Path="/6216EDBD/62172AF6" Ref="J?"  Part="1" 
F 0 "J?" H 5450 3450 50  0000 C CNN
F 1 "Conn_01x04_Male" V 5300 3700 50  0000 C CNN
F 2 "Connector_JST:JST_EH_B4B-EH-A_1x04_P2.50mm_Vertical" H 5350 3700 50  0001 C CNN
F 3 "~" H 5350 3700 50  0001 C CNN
	1    5350 3700
	1    0    0    -1  
$EndComp
$Comp
L Connector:Conn_01x04_Male J?
U 1 1 62172AFC
P 6050 3700
AR Path="/62172AFC" Ref="J?"  Part="1" 
AR Path="/6216EDBD/62172AFC" Ref="J?"  Part="1" 
F 0 "J?" H 6150 3450 50  0000 C CNN
F 1 "Conn_01x04_Male" V 6000 3700 50  0000 C CNN
F 2 "Connector_JST:JST_EH_B4B-EH-A_1x04_P2.50mm_Vertical" H 6050 3700 50  0001 C CNN
F 3 "~" H 6050 3700 50  0001 C CNN
	1    6050 3700
	1    0    0    -1  
$EndComp
Text Label 4850 3700 0    50   ~ 0
D1I
Text Label 4850 3800 0    50   ~ 0
D1Cl
Text Label 5550 3700 0    50   ~ 0
D2I
Text Label 5550 3800 0    50   ~ 0
D2Cl
Text Label 6250 3700 0    50   ~ 0
D3I
Text Label 6250 3800 0    50   ~ 0
D3Cl
$Comp
L power:GNDD #PWR?
U 1 1 62172B08
P 4950 3900
AR Path="/62172B08" Ref="#PWR?"  Part="1" 
AR Path="/6216EDBD/62172B08" Ref="#PWR?"  Part="1" 
F 0 "#PWR?" H 4950 3650 50  0001 C CNN
F 1 "GNDD" H 4954 3745 50  0000 C CNN
F 2 "" H 4950 3900 50  0001 C CNN
F 3 "" H 4950 3900 50  0001 C CNN
	1    4950 3900
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR?
U 1 1 62172B0E
P 5650 3900
AR Path="/62172B0E" Ref="#PWR?"  Part="1" 
AR Path="/6216EDBD/62172B0E" Ref="#PWR?"  Part="1" 
F 0 "#PWR?" H 5650 3650 50  0001 C CNN
F 1 "GNDD" H 5654 3745 50  0000 C CNN
F 2 "" H 5650 3900 50  0001 C CNN
F 3 "" H 5650 3900 50  0001 C CNN
	1    5650 3900
	1    0    0    -1  
$EndComp
$Comp
L power:GNDD #PWR?
U 1 1 62172B14
P 6350 3900
AR Path="/62172B14" Ref="#PWR?"  Part="1" 
AR Path="/6216EDBD/62172B14" Ref="#PWR?"  Part="1" 
F 0 "#PWR?" H 6350 3650 50  0001 C CNN
F 1 "GNDD" H 6354 3745 50  0000 C CNN
F 2 "" H 6350 3900 50  0001 C CNN
F 3 "" H 6350 3900 50  0001 C CNN
	1    6350 3900
	1    0    0    -1  
$EndComp
Wire Wire Line
	6350 3900 6250 3900
Wire Wire Line
	4850 3900 4950 3900
Wire Wire Line
	5650 3900 5550 3900
Wire Wire Line
	4850 3600 4950 3600
Wire Wire Line
	5550 3600 5650 3600
Wire Wire Line
	6250 3600 6350 3600
$Sheet
S 4550 2700 700  500 
U 62172B22
F0 "sheet62172AEA" 50
F1 "file62103A36.sch" 50
F2 "V-DRO_1" I R 5250 3100 50 
F3 "V-DR_2" I R 5250 2950 50 
F4 "V-DRO_3" I R 5250 2800 50 
F5 "1,5V" I L 4550 2800 50 
F6 "3,3V" I L 4550 2950 50 
F7 "5V" I L 4550 3100 50 
$EndSheet
Wire Wire Line
	6350 2800 5250 2800
Wire Wire Line
	6350 2800 6350 3600
Wire Wire Line
	5650 2950 5250 2950
Wire Wire Line
	5650 2950 5650 3600
Wire Wire Line
	4950 3350 5550 3350
Wire Wire Line
	5550 3350 5550 3100
Wire Wire Line
	5550 3100 5250 3100
Wire Wire Line
	4950 3350 4950 3600
$Comp
L power:+3.3V #PWR?
U 1 1 62172B30
P 4550 2950
AR Path="/62172B30" Ref="#PWR?"  Part="1" 
AR Path="/6216EDBD/62172B30" Ref="#PWR?"  Part="1" 
F 0 "#PWR?" H 4550 2800 50  0001 C CNN
F 1 "+3.3V" V 4550 3200 50  0000 C CNN
F 2 "" H 4550 2950 50  0001 C CNN
F 3 "" H 4550 2950 50  0001 C CNN
	1    4550 2950
	0    -1   -1   0   
$EndComp
$Comp
L power:+5V #PWR?
U 1 1 62172B36
P 4550 3100
AR Path="/62172B36" Ref="#PWR?"  Part="1" 
AR Path="/6216EDBD/62172B36" Ref="#PWR?"  Part="1" 
F 0 "#PWR?" H 4550 2950 50  0001 C CNN
F 1 "+5V" V 4550 3300 50  0000 C CNN
F 2 "" H 4550 3100 50  0001 C CNN
F 3 "" H 4550 3100 50  0001 C CNN
	1    4550 3100
	0    -1   -1   0   
$EndComp
Text GLabel 4450 2800 0    50   Input ~ 0
+1,5V
Wire Wire Line
	4450 2800 4550 2800
$EndSCHEMATC

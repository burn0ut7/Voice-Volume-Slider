AudioSignalResClass {
 Inputs {
  IOPItemInputClass {
   id 1
   name "IsInPlayerVehicle"
   tl -317.143 -972.857
   children {
    7
   }
   valueMax 1
  }
 }
 Ops {
  IOPItemOpConvertorClass {
   id 7
   name "Speaker gain"
   tl -106 -973
   children {
    4
   }
   inputs {
    ConnectionClass connection {
     id 1
     port 0
    }
   }
   Default 0
   Intervals {
    IOPItemOpConvertorRange "0" {
     min 0.0019835234
     max 0.0020433664
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "1" {
     min 0.0021055937
     max 0.0021654367
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "2" {
     min 0.0022276640
     max 0.0022875071
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "3" {
     min 0.0023497343
     max 0.0024095774
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "4" {
     min 0.0024718046
     max 0.0025316477
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "5" {
     min 0.0025938749
     max 0.0026537180
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "6" {
     min 0.0027159452
     max 0.0027757883
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "7" {
     min 0.0028380156
     max 0.0028978586
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "8" {
     min 0.0029600859
     max 0.0030199289
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "9" {
     min 0.0030821562
     max 0.0031419992
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "10" {
     min 0.0032042265
     max 0.0032640696
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "11" {
     min 0.0033262968
     max 0.0033861399
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "12" {
     min 0.0034483671
     max 0.0035082102
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "13" {
     min 0.0035704374
     max 0.0036302805
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "14" {
     min 0.0036925077
     max 0.0037523508
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "15" {
     min 0.0038145781
     max 0.0038744211
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "16" {
     min 0.0039366484
     max 0.0039964914
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "17" {
     min 0.0040587187
     max 0.0041185617
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "18" {
     min 0.0041807890
     max 0.0042406321
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "19" {
     min 0.0043028593
     max 0.0043627024
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "20" {
     min 0.0044249296
     max 0.0044847727
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "21" {
     min 0.0045469999
     max 0.0046068430
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "22" {
     min 0.0046690702
     max 0.0047289133
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "23" {
     min 0.0047911406
     max 0.0048509836
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "24" {
     min 0.0049132109
     max 0.0049730539
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "25" {
     min 0.0050352812
     max 0.0050951242
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "26" {
     min 0.0054014921
     max 0.0054613352
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "27" {
     min 0.0055235624
     max 0.0055834055
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "28" {
     min 0.0056456327
     max 0.0057054758
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "29" {
     min 0.0057677031
     max 0.0058275461
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "30" {
     min 0.0058897734
     max 0.0059496164
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "31" {
     min 0.0060118437
     max 0.0060716867
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "32" {
     min 0.0061339140
     max 0.0061937571
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "33" {
     min 0.0062559843
     max 0.0063158274
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "34" {
     min 0.0063780546
     max 0.0064378977
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "35" {
     min 0.0065001249
     max 0.0065599680
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "36" {
     min 0.0066221952
     max 0.0066820383
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "37" {
     min 0.0067442656
     max 0.0068041086
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "38" {
     min 0.0068663359
     max 0.0069261789
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "39" {
     min 0.0069884062
     max 0.0070482492
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "40" {
     min 0.0071104765
     max 0.0071703196
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "41" {
     min 0.0072325468
     max 0.0072923899
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "42" {
     min 0.0073546171
     max 0.0074144602
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "43" {
     min 0.0074766874
     max 0.0075365305
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "44" {
     min 0.0075987577
     max 0.0076586008
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "45" {
     min 0.0077208281
     max 0.0077806711
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "46" {
     min 0.0078428984
     max 0.0079027414
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "47" {
     min 0.0079649687
     max 0.0080248117
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "48" {
     min 0.0080870390
     max 0.0081468821
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "49" {
     min 0.0082091093
     max 0.0082689524
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "50" {
     min 0.0083311796
     max 0.0083910227
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "51" {
     min 0.0084532499
     max 0.0085130930
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "52" {
     min 0.9914854765
     max 0.9915453196
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "53" {
     min 0.9916075468
     max 0.9916673899
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "54" {
     min 0.9917296171
     max 0.9917894602
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "55" {
     min 0.9918516874
     max 0.9919115305
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "56" {
     min 0.9919737577
     max 0.9920336008
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "57" {
     min 0.9920958281
     max 0.9921556711
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "58" {
     min 0.9922178984
     max 0.9922777414
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "59" {
     min 0.9923399687
     max 0.9923998117
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "60" {
     min 0.9924620390
     max 0.9925218821
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "61" {
     min 0.9925841093
     max 0.9926439524
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "62" {
     min 0.9927061796
     max 0.9927660227
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "63" {
     min 0.9928282499
     max 0.9928880930
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "64" {
     min 0.9929503202
     max 0.9930101633
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "65" {
     min 0.9930723906
     max 0.9931322336
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "66" {
     min 0.9931944609
     max 0.9932543039
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "67" {
     min 0.9933165312
     max 0.9933763742
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "68" {
     min 0.9934386015
     max 0.9934984446
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "69" {
     min 0.9935606718
     max 0.9936205149
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "70" {
     min 0.9936827421
     max 0.9937425852
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "71" {
     min 0.9938048124
     max 0.9938646555
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "72" {
     min 0.9939268827
     max 0.9939867258
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "73" {
     min 0.9940489531
     max 0.9941087961
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "74" {
     min 0.9941710234
     max 0.9942308664
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "75" {
     min 0.9942930937
     max 0.9943529367
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "76" {
     min 0.9944151640
     max 0.9944750071
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "77" {
     min 0.9945372343
     max 0.9945970774
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "78" {
     min 0.9949034452
     max 0.9949632883
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "79" {
     min 0.9950255156
     max 0.9950853586
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "80" {
     min 0.9951475859
     max 0.9952074289
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "81" {
     min 0.9952696562
     max 0.9953294992
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "82" {
     min 0.9953917265
     max 0.9954515696
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "83" {
     min 0.9955137968
     max 0.9955736399
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "84" {
     min 0.9956358671
     max 0.9956957102
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "85" {
     min 0.9957579374
     max 0.9958177805
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "86" {
     min 0.9958800077
     max 0.9959398508
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "87" {
     min 0.9960020781
     max 0.9960619211
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "88" {
     min 0.9961241484
     max 0.9961839914
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "89" {
     min 0.9962462187
     max 0.9963060617
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "90" {
     min 0.9963682890
     max 0.9964281321
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "91" {
     min 0.9964903593
     max 0.9965502024
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "92" {
     min 0.9966124296
     max 0.9966722727
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "93" {
     min 0.9967344999
     max 0.9967943430
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "94" {
     min 0.9968565702
     max 0.9969164133
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "95" {
     min 0.9969786406
     max 0.9970384836
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "96" {
     min 0.9971007109
     max 0.9971605539
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "97" {
     min 0.9972227812
     max 0.9972826242
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "98" {
     min 0.9973448515
     max 0.9974046946
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "99" {
     min 0.9974669218
     max 0.9975267649
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "100" {
     min 0.9975889921
     max 0.9976488352
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "101" {
     min 0.9977110624
     max 0.9977709055
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "102" {
     min 0.9978331327
     max 0.9978929758
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "103" {
     min 0.9979552031
     max 0.9980150461
     "out" 0.000000000
    }
   }
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 4
   name "Gain"
   tl 104.179 -970.821
   input 7
  }
 }
 compiled IOPCompiledClass {
  visited {
   5 7 6
  }
  ins {
   IOPCompiledIn {
    data {
     1 3
    }
   }
  }
  ops {
   IOPCompiledOp {
    data {
     1 2 2 0 0
    }
   }
  }
  outs {
   IOPCompiledOut {
    data {
     0
    }
   }
  }
  processed 3
  version 2
 }
}

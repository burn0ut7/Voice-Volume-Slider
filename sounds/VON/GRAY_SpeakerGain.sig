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
     min 0.00196
     max 0.00204
     "out" 0.00
    }
    IOPItemOpConvertorRange "1" {
     min 0.00206
     max 0.00214
     "out" 0.05
    }
    IOPItemOpConvertorRange "2" {
     min 0.00216
     max 0.00224
     "out" 0.10
    }
    IOPItemOpConvertorRange "3" {
     min 0.00226
     max 0.00234
     "out" 0.15
    }
    IOPItemOpConvertorRange "4" {
     min 0.00236
     max 0.00244
     "out" 0.20
    }
    IOPItemOpConvertorRange "5" {
     min 0.00246
     max 0.00254
     "out" 0.25
    }
    IOPItemOpConvertorRange "6" {
     min 0.00256
     max 0.00264
     "out" 0.30
    }
    IOPItemOpConvertorRange "7" {
     min 0.00266
     max 0.00274
     "out" 0.35
    }
    IOPItemOpConvertorRange "8" {
     min 0.00276
     max 0.00284
     "out" 0.40
    }
    IOPItemOpConvertorRange "9" {
     min 0.00286
     max 0.00294
     "out" 0.45
    }
    IOPItemOpConvertorRange "10" {
     min 0.00296
     max 0.00304
     "out" 0.50
    }
    IOPItemOpConvertorRange "11" {
     min 0.00306
     max 0.00314
     "out" 0.55
    }
    IOPItemOpConvertorRange "12" {
     min 0.00316
     max 0.00324
     "out" 0.60
    }
    IOPItemOpConvertorRange "13" {
     min 0.00326
     max 0.00334
     "out" 0.65
    }
    IOPItemOpConvertorRange "14" {
     min 0.00336
     max 0.00344
     "out" 0.70
    }
    IOPItemOpConvertorRange "15" {
     min 0.00346
     max 0.00354
     "out" 0.75
    }
    IOPItemOpConvertorRange "16" {
     min 0.00356
     max 0.00364
     "out" 0.80
    }
    IOPItemOpConvertorRange "17" {
     min 0.00366
     max 0.00374
     "out" 0.85
    }
    IOPItemOpConvertorRange "18" {
     min 0.00376
     max 0.00384
     "out" 0.90
    }
    IOPItemOpConvertorRange "19" {
     min 0.00386
     max 0.00394
     "out" 0.95
    }
    IOPItemOpConvertorRange "20" {
     min 0.00396
     max 0.00404
     "out" 1.00
    }
    IOPItemOpConvertorRange "21" {
     min 0.00406
     max 0.00414
     "out" 1.05
    }
    IOPItemOpConvertorRange "22" {
     min 0.00416
     max 0.00424
     "out" 1.10
    }
    IOPItemOpConvertorRange "23" {
     min 0.00426
     max 0.00434
     "out" 1.15
    }
    IOPItemOpConvertorRange "24" {
     min 0.00436
     max 0.00444
     "out" 1.20
    }
    IOPItemOpConvertorRange "25" {
     min 0.00446
     max 0.00454
     "out" 1.25
    }
    IOPItemOpConvertorRange "26" {
     min 0.00496
     max 0.00504
     "out" 0.00
    }
    IOPItemOpConvertorRange "27" {
     min 0.00506
     max 0.00514
     "out" 0.05
    }
    IOPItemOpConvertorRange "28" {
     min 0.00516
     max 0.00524
     "out" 0.10
    }
    IOPItemOpConvertorRange "29" {
     min 0.00526
     max 0.00534
     "out" 0.15
    }
    IOPItemOpConvertorRange "30" {
     min 0.00536
     max 0.00544
     "out" 0.20
    }
    IOPItemOpConvertorRange "31" {
     min 0.00546
     max 0.00554
     "out" 0.25
    }
    IOPItemOpConvertorRange "32" {
     min 0.00556
     max 0.00564
     "out" 0.30
    }
    IOPItemOpConvertorRange "33" {
     min 0.00566
     max 0.00574
     "out" 0.35
    }
    IOPItemOpConvertorRange "34" {
     min 0.00576
     max 0.00584
     "out" 0.40
    }
    IOPItemOpConvertorRange "35" {
     min 0.00586
     max 0.00594
     "out" 0.45
    }
    IOPItemOpConvertorRange "36" {
     min 0.00596
     max 0.00604
     "out" 0.50
    }
    IOPItemOpConvertorRange "37" {
     min 0.00606
     max 0.00614
     "out" 0.55
    }
    IOPItemOpConvertorRange "38" {
     min 0.00616
     max 0.00624
     "out" 0.60
    }
    IOPItemOpConvertorRange "39" {
     min 0.00626
     max 0.00634
     "out" 0.65
    }
    IOPItemOpConvertorRange "40" {
     min 0.00636
     max 0.00644
     "out" 0.70
    }
    IOPItemOpConvertorRange "41" {
     min 0.00646
     max 0.00654
     "out" 0.75
    }
    IOPItemOpConvertorRange "42" {
     min 0.00656
     max 0.00664
     "out" 0.80
    }
    IOPItemOpConvertorRange "43" {
     min 0.00666
     max 0.00674
     "out" 0.85
    }
    IOPItemOpConvertorRange "44" {
     min 0.00676
     max 0.00684
     "out" 0.90
    }
    IOPItemOpConvertorRange "45" {
     min 0.00686
     max 0.00694
     "out" 0.95
    }
    IOPItemOpConvertorRange "46" {
     min 0.00696
     max 0.00704
     "out" 1.00
    }
    IOPItemOpConvertorRange "47" {
     min 0.00706
     max 0.00714
     "out" 1.05
    }
    IOPItemOpConvertorRange "48" {
     min 0.00716
     max 0.00724
     "out" 1.10
    }
    IOPItemOpConvertorRange "49" {
     min 0.00726
     max 0.00734
     "out" 1.15
    }
    IOPItemOpConvertorRange "50" {
     min 0.00736
     max 0.00744
     "out" 1.20
    }
    IOPItemOpConvertorRange "51" {
     min 0.00746
     max 0.00754
     "out" 1.25
    }
    IOPItemOpConvertorRange "52" {
     min 0.99246
     max 0.99254
     "out" 1.25
    }
    IOPItemOpConvertorRange "53" {
     min 0.99256
     max 0.99264
     "out" 1.20
    }
    IOPItemOpConvertorRange "54" {
     min 0.99266
     max 0.99274
     "out" 1.15
    }
    IOPItemOpConvertorRange "55" {
     min 0.99276
     max 0.99284
     "out" 1.10
    }
    IOPItemOpConvertorRange "56" {
     min 0.99286
     max 0.99294
     "out" 1.05
    }
    IOPItemOpConvertorRange "57" {
     min 0.99296
     max 0.99304
     "out" 1.00
    }
    IOPItemOpConvertorRange "58" {
     min 0.99306
     max 0.99314
     "out" 0.95
    }
    IOPItemOpConvertorRange "59" {
     min 0.99316
     max 0.99324
     "out" 0.90
    }
    IOPItemOpConvertorRange "60" {
     min 0.99326
     max 0.99334
     "out" 0.85
    }
    IOPItemOpConvertorRange "61" {
     min 0.99336
     max 0.99344
     "out" 0.80
    }
    IOPItemOpConvertorRange "62" {
     min 0.99346
     max 0.99354
     "out" 0.75
    }
    IOPItemOpConvertorRange "63" {
     min 0.99356
     max 0.99364
     "out" 0.70
    }
    IOPItemOpConvertorRange "64" {
     min 0.99366
     max 0.99374
     "out" 0.65
    }
    IOPItemOpConvertorRange "65" {
     min 0.99376
     max 0.99384
     "out" 0.60
    }
    IOPItemOpConvertorRange "66" {
     min 0.99386
     max 0.99394
     "out" 0.55
    }
    IOPItemOpConvertorRange "67" {
     min 0.99396
     max 0.99404
     "out" 0.50
    }
    IOPItemOpConvertorRange "68" {
     min 0.99406
     max 0.99414
     "out" 0.45
    }
    IOPItemOpConvertorRange "69" {
     min 0.99416
     max 0.99424
     "out" 0.40
    }
    IOPItemOpConvertorRange "70" {
     min 0.99426
     max 0.99434
     "out" 0.35
    }
    IOPItemOpConvertorRange "71" {
     min 0.99436
     max 0.99444
     "out" 0.30
    }
    IOPItemOpConvertorRange "72" {
     min 0.99446
     max 0.99454
     "out" 0.25
    }
    IOPItemOpConvertorRange "73" {
     min 0.99456
     max 0.99464
     "out" 0.20
    }
    IOPItemOpConvertorRange "74" {
     min 0.99466
     max 0.99474
     "out" 0.15
    }
    IOPItemOpConvertorRange "75" {
     min 0.99476
     max 0.99484
     "out" 0.10
    }
    IOPItemOpConvertorRange "76" {
     min 0.99486
     max 0.99494
     "out" 0.05
    }
    IOPItemOpConvertorRange "77" {
     min 0.99496
     max 0.99504
     "out" 0.00
    }
    IOPItemOpConvertorRange "78" {
     min 0.99546
     max 0.99554
     "out" 1.25
    }
    IOPItemOpConvertorRange "79" {
     min 0.99556
     max 0.99564
     "out" 1.20
    }
    IOPItemOpConvertorRange "80" {
     min 0.99566
     max 0.99574
     "out" 1.15
    }
    IOPItemOpConvertorRange "81" {
     min 0.99576
     max 0.99584
     "out" 1.10
    }
    IOPItemOpConvertorRange "82" {
     min 0.99586
     max 0.99594
     "out" 1.05
    }
    IOPItemOpConvertorRange "83" {
     min 0.99596
     max 0.99604
     "out" 1.00
    }
    IOPItemOpConvertorRange "84" {
     min 0.99606
     max 0.99614
     "out" 0.95
    }
    IOPItemOpConvertorRange "85" {
     min 0.99616
     max 0.99624
     "out" 0.90
    }
    IOPItemOpConvertorRange "86" {
     min 0.99626
     max 0.99634
     "out" 0.85
    }
    IOPItemOpConvertorRange "87" {
     min 0.99636
     max 0.99644
     "out" 0.80
    }
    IOPItemOpConvertorRange "88" {
     min 0.99646
     max 0.99654
     "out" 0.75
    }
    IOPItemOpConvertorRange "89" {
     min 0.99656
     max 0.99664
     "out" 0.70
    }
    IOPItemOpConvertorRange "90" {
     min 0.99666
     max 0.99674
     "out" 0.65
    }
    IOPItemOpConvertorRange "91" {
     min 0.99676
     max 0.99684
     "out" 0.60
    }
    IOPItemOpConvertorRange "92" {
     min 0.99686
     max 0.99694
     "out" 0.55
    }
    IOPItemOpConvertorRange "93" {
     min 0.99696
     max 0.99704
     "out" 0.50
    }
    IOPItemOpConvertorRange "94" {
     min 0.99706
     max 0.99714
     "out" 0.45
    }
    IOPItemOpConvertorRange "95" {
     min 0.99716
     max 0.99724
     "out" 0.40
    }
    IOPItemOpConvertorRange "96" {
     min 0.99726
     max 0.99734
     "out" 0.35
    }
    IOPItemOpConvertorRange "97" {
     min 0.99736
     max 0.99744
     "out" 0.30
    }
    IOPItemOpConvertorRange "98" {
     min 0.99746
     max 0.99754
     "out" 0.25
    }
    IOPItemOpConvertorRange "99" {
     min 0.99756
     max 0.99764
     "out" 0.20
    }
    IOPItemOpConvertorRange "100" {
     min 0.99766
     max 0.99774
     "out" 0.15
    }
    IOPItemOpConvertorRange "101" {
     min 0.99776
     max 0.99784
     "out" 0.10
    }
    IOPItemOpConvertorRange "102" {
     min 0.99786
     max 0.99794
     "out" 0.05
    }
    IOPItemOpConvertorRange "103" {
     min 0.99796
     max 0.99804
     "out" 0.00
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

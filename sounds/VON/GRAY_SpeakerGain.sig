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
    8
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
     min 0.99796
     max 0.99804
     "out" 0.00
    }
    IOPItemOpConvertorRange "22" {
     min 0.99786
     max 0.99794
     "out" 0.05
    }
    IOPItemOpConvertorRange "23" {
     min 0.99776
     max 0.99784
     "out" 0.10
    }
    IOPItemOpConvertorRange "24" {
     min 0.99766
     max 0.99774
     "out" 0.15
    }
    IOPItemOpConvertorRange "25" {
     min 0.99756
     max 0.99764
     "out" 0.20
    }
    IOPItemOpConvertorRange "26" {
     min 0.99746
     max 0.99754
     "out" 0.25
    }
    IOPItemOpConvertorRange "27" {
     min 0.99736
     max 0.99744
     "out" 0.30
    }
    IOPItemOpConvertorRange "28" {
     min 0.99726
     max 0.99734
     "out" 0.35
    }
    IOPItemOpConvertorRange "29" {
     min 0.99716
     max 0.99724
     "out" 0.40
    }
    IOPItemOpConvertorRange "30" {
     min 0.99706
     max 0.99714
     "out" 0.45
    }
    IOPItemOpConvertorRange "31" {
     min 0.99696
     max 0.99704
     "out" 0.50
    }
    IOPItemOpConvertorRange "32" {
     min 0.99686
     max 0.99694
     "out" 0.55
    }
    IOPItemOpConvertorRange "33" {
     min 0.99676
     max 0.99684
     "out" 0.60
    }
    IOPItemOpConvertorRange "34" {
     min 0.99666
     max 0.99674
     "out" 0.65
    }
    IOPItemOpConvertorRange "35" {
     min 0.99656
     max 0.99664
     "out" 0.70
    }
    IOPItemOpConvertorRange "36" {
     min 0.99646
     max 0.99654
     "out" 0.75
    }
    IOPItemOpConvertorRange "37" {
     min 0.99636
     max 0.99644
     "out" 0.80
    }
    IOPItemOpConvertorRange "38" {
     min 0.99626
     max 0.99634
     "out" 0.85
    }
    IOPItemOpConvertorRange "39" {
     min 0.99616
     max 0.99624
     "out" 0.90
    }
    IOPItemOpConvertorRange "40" {
     min 0.99606
     max 0.99614
     "out" 0.95
    }
    IOPItemOpConvertorRange "41" {
     min 0.99596
     max 0.99604
     "out" 1.00
    }
   }
  }
  IOPItemOpSmootherClass {
   id 8
   name "Voice level transition"
   tl 110 -973
   children {
    4
   }
   inputs {
    ConnectionClass connection {
     id 7
     port 0
    }
   }
   "Fade In Time" 30
   "Fade Out Time" 30
   "Fade In Type" "S-curve"
   "Fade Out Type" "S-curve"
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 4
   name "Gain"
   tl 370 -973
   input 8
  }
 }
 compiled IOPCompiledClass {
  visited {
   5 7 135 6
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
     1 65539 2 0 0
    }
   }
   IOPCompiledOp {
    data {
     1 2 2 1 0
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
  processed 4
  version 2
 }
}

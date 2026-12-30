AudioSignalResClass {
 Inputs {
  IOPItemInputClass {
   id 1
   name "IsInPlayerVehicle"
   tl -317.143 -972.857
   children {
    5
   }
   valueMax 1
  }
  IOPInputValueClass {
   id 2
   name "Marker scale"
   tl -640 -560
   children {
    5
   }
   value 131072
  }
  IOPInputValueClass {
   id 3
   name "Slot size"
   tl -640 -400
   children {
    6
   }
   value 1024
  }
 }
 Ops {
  IOPItemOpMulClass {
   id 5
   name "Read marker"
   tl -440 -640
   children {
    6
   }
   inputs {
    ConnectionClass connection {
     id 1
     port 0
    }
    ConnectionClass connection {
     id 2
     port 0
    }
   }
  }
  IOPItemOpModuloClass {
   id 6
   name "Dial setting"
   tl -240 -640
   children {
    7
   }
   inputs {
    ConnectionClass connection {
     id 5
     port 0
    }
    ConnectionClass connection {
     id 3
     port 1
    }
   }
   Divisor 1024
  }
  IOPItemOpConvertorClass {
   id 7
   name "Headset right"
   tl -106 -973
   children {
    4
   }
   inputs {
    ConnectionClass connection {
     id 6
     port 0
    }
   }
   Default 0
   Intervals {
    IOPItemOpConvertorRange "0" {
     min 15.750000000000
     max 28.500000000000
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "1" {
     min 31.750000000000
     max 44.500000000000
     "out" 0.200000000
    }
    IOPItemOpConvertorRange "2" {
     min 47.750000000000
     max 60.500000000000
     "out" 0.300000000
    }
    IOPItemOpConvertorRange "3" {
     min 63.750000000000
     max 76.500000000000
     "out" 0.400000000
    }
    IOPItemOpConvertorRange "4" {
     min 79.750000000000
     max 92.500000000000
     "out" 0.500000000
    }
    IOPItemOpConvertorRange "5" {
     min 95.750000000000
     max 108.500000000000
     "out" 0.600000000
    }
    IOPItemOpConvertorRange "6" {
     min 111.750000000000
     max 124.500000000000
     "out" 0.700000000
    }
    IOPItemOpConvertorRange "7" {
     min 127.750000000000
     max 140.500000000000
     "out" 0.800000000
    }
    IOPItemOpConvertorRange "8" {
     min 143.750000000000
     max 156.500000000000
     "out" 0.900000000
    }
    IOPItemOpConvertorRange "9" {
     min 159.750000000000
     max 172.500000000000
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "10" {
     min 175.750000000000
     max 188.500000000000
     "out" 1.100000000
    }
    IOPItemOpConvertorRange "11" {
     min 191.750000000000
     max 204.500000000000
     "out" 1.200000000
    }
    IOPItemOpConvertorRange "12" {
     min 207.750000000000
     max 220.500000000000
     "out" 1.300000000
    }
    IOPItemOpConvertorRange "13" {
     min 223.750000000000
     max 236.500000000000
     "out" 1.400000000
    }
    IOPItemOpConvertorRange "14" {
     min 239.750000000000
     max 252.500000000000
     "out" 1.500000000
    }
    IOPItemOpConvertorRange "15" {
     min 255.750000000000
     max 268.500000000000
     "out" 1.600000000
    }
    IOPItemOpConvertorRange "16" {
     min 271.750000000000
     max 284.500000000000
     "out" 1.700000000
    }
    IOPItemOpConvertorRange "17" {
     min 287.750000000000
     max 300.500000000000
     "out" 1.800000000
    }
    IOPItemOpConvertorRange "18" {
     min 303.750000000000
     max 316.500000000000
     "out" 1.900000000
    }
    IOPItemOpConvertorRange "19" {
     min 319.750000000000
     max 332.500000000000
     "out" 2.000000000
    }
    IOPItemOpConvertorRange "20" {
     min 335.750000000000
     max 348.500000000000
     "out" 0.141421356
    }
    IOPItemOpConvertorRange "21" {
     min 351.750000000000
     max 364.500000000000
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "22" {
     min 367.750000000000
     max 380.500000000000
     "out" 0.424264069
    }
    IOPItemOpConvertorRange "23" {
     min 383.750000000000
     max 396.500000000000
     "out" 0.565685425
    }
    IOPItemOpConvertorRange "24" {
     min 399.750000000000
     max 412.500000000000
     "out" 0.707106781
    }
    IOPItemOpConvertorRange "25" {
     min 415.750000000000
     max 428.500000000000
     "out" 0.848528137
    }
    IOPItemOpConvertorRange "26" {
     min 431.750000000000
     max 444.500000000000
     "out" 0.989949494
    }
    IOPItemOpConvertorRange "27" {
     min 447.750000000000
     max 460.500000000000
     "out" 1.131370850
    }
    IOPItemOpConvertorRange "28" {
     min 463.750000000000
     max 476.500000000000
     "out" 1.272792206
    }
    IOPItemOpConvertorRange "29" {
     min 479.750000000000
     max 492.500000000000
     "out" 1.414213562
    }
    IOPItemOpConvertorRange "30" {
     min 495.750000000000
     max 508.500000000000
     "out" 1.555634919
    }
    IOPItemOpConvertorRange "31" {
     min 511.750000000000
     max 524.500000000000
     "out" 1.697056275
    }
    IOPItemOpConvertorRange "32" {
     min 527.750000000000
     max 540.500000000000
     "out" 1.838477631
    }
    IOPItemOpConvertorRange "33" {
     min 543.750000000000
     max 556.500000000000
     "out" 1.979898987
    }
    IOPItemOpConvertorRange "34" {
     min 559.750000000000
     max 572.500000000000
     "out" 2.121320344
    }
    IOPItemOpConvertorRange "35" {
     min 575.750000000000
     max 588.500000000000
     "out" 2.262741700
    }
    IOPItemOpConvertorRange "36" {
     min 591.750000000000
     max 604.500000000000
     "out" 2.404163056
    }
    IOPItemOpConvertorRange "37" {
     min 607.750000000000
     max 620.500000000000
     "out" 2.545584412
    }
    IOPItemOpConvertorRange "38" {
     min 623.750000000000
     max 636.500000000000
     "out" 2.687005769
    }
    IOPItemOpConvertorRange "39" {
     min 639.750000000000
     max 652.500000000000
     "out" 2.828427125
    }
   }
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 4
   name "Right"
   tl 104.179 -970.821
   input 7
  }
 }
 compiled IOPCompiledClass {
  visited {
   261 133 5 15 135 263 6
  }
  ins {
   IOPCompiledIn {
    data {
     1 3
    }
   }
   IOPCompiledIn {
    data {
     1 3
    }
   }
   IOPCompiledIn {
    data {
     1 65539
    }
   }
  }
  ops {
   IOPCompiledOp {
    data {
     1 65539 4 0 0 65536 0
    }
   }
   IOPCompiledOp {
    data {
     1 131075 4 1 0 131072 1
    }
   }
   IOPCompiledOp {
    data {
     1 2 2 65537 0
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
  processed 7
  version 2
 }
}

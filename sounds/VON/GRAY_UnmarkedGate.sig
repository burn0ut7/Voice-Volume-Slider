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
   name "Unmarked gate"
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
   Default 1
   Intervals {
    IOPItemOpConvertorRange "0" {
     min 0.001983582973
     max 0.005095064640
     "out" 0.000000
    }
    IOPItemOpConvertorRange "1" {
     min 0.005401551723
     max 0.008513033390
     "out" 0.000000
    }
    IOPItemOpConvertorRange "2" {
     min 0.009796082973
     max 0.009855806828
     "out" 0.000000
    }
    IOPItemOpConvertorRange "3" {
     min 0.011749207973
     max 0.014860689640
     "out" 0.000000
    }
    IOPItemOpConvertorRange "4" {
     min 0.015167176723
     max 0.018278658390
     "out" 0.000000
    }
    IOPItemOpConvertorRange "5" {
     min 0.981719911098
     max 0.984831392765
     "out" 0.000000
    }
    IOPItemOpConvertorRange "6" {
     min 0.985137879848
     max 0.988249361515
     "out" 0.000000
    }
    IOPItemOpConvertorRange "7" {
     min 0.990142762661
     max 0.990202486515
     "out" 0.000000
    }
    IOPItemOpConvertorRange "8" {
     min 0.991485536098
     max 0.994597017765
     "out" 0.000000
    }
    IOPItemOpConvertorRange "9" {
     min 0.994903504848
     max 0.998014986515
     "out" 0.000000
    }
   }
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 4
   name "Pass"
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

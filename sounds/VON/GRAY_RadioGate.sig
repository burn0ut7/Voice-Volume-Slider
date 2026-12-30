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
   name "Radio gate"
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
     min 0.001953601837
     max 0.005095064640
     "out" 1.000000
    }
    IOPItemOpConvertorRange "1" {
     min 0.005371570587
     max 0.008513033390
     "out" 1.000000
    }
    IOPItemOpConvertorRange "2" {
     min 0.991455554962
     max 0.994597017765
     "out" 1.000000
    }
    IOPItemOpConvertorRange "3" {
     min 0.994873523712
     max 0.998014986515
     "out" 1.000000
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

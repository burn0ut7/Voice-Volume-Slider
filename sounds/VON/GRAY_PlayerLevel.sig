AudioSignalResClass {
 Inputs {
  IOPItemInputClass {
   id 1
   name "IsInPlayerVehicle"
   tl -1712 -736
   children {
    5
   }
   valueMax 1
  }
  IOPInputValueClass {
   id 2
   name "Marker scale"
   tl -1712 -544
   children {
    5
   }
   value 16777216
  }
  IOPInputValueClass {
   id 3
   name "Slot size"
   tl -1440 -416
   children {
    6
   }
   value 2048
  }
  IOPInputValueClass {
   id 12
   name "One percent"
   tl -96 -336
   children {
    9
   }
   value 2
  }
  IOPInputValueClass {
   id 13
   name "Half percent"
   tl -480 -368
   children {
    10
   }
   value 0.5
  }
  IOPInputValueClass {
   id 14
   name "Offset to muffled half step"
   tl -1072 -128
   children {
    16
   }
   value 495
  }
 }
 Ops {
  IOPItemOpMulClass {
   id 5
   name "Read marker"
   tl -1440 -672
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
   name "Listener setting"
   tl -1184 -608
   children {
    15 16 18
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
   Divisor 2048
  }
  IOPItemOpConvertorClass {
   id 15
   name "Through panel"
   tl -896 -304
   children {
    17 20
   }
   inputs {
    ConnectionClass "6:0" {
     id 6
     port 0
    }
   }
   Default 0
   Intervals {
    IOPItemOpConvertorRange "0" {
     min 8.5
     max 508.5
     "out" 1
    }
   }
  }
  IOPItemOpSumClass {
   id 16
   name "Half steps to restore"
   tl -896 -128
   children {
    17
   }
   inputs {
    ConnectionClass "6:0" {
     id 6
     port 0
    }
    ConnectionClass "14:0" {
     id 14
     port 0
    }
   }
  }
  IOPItemOpMulClass {
   id 17
   name "Apply only to solid panels"
   tl -672 -224
   children {
    18
   }
   inputs {
    ConnectionClass "15:0" {
     id 15
     port 0
    }
    ConnectionClass "16:0" {
     id 16
     port 0
    }
   }
  }
  IOPItemOpSumClass {
   id 18
   name "Original listener setting"
   tl -384 -608
   children {
    10 9
   }
   inputs {
    ConnectionClass "6:0" {
     id 6
     port 0
    }
    ConnectionClass "17:0" {
     id 17
     port 0
    }
   }
  }
  IOPItemOpMulClass {
   id 10
   name "Percentage"
   tl -120 -672
   children {
    8
   }
   inputs {
    ConnectionClass "18:0" {
     id 18
     port 0
    }
    ConnectionClass "13:0" {
     id 13
     port 0
    }
   }
  }
  IOPItemOpCeilClass {
   id 8
   name "Whole percentage"
   tl -48 -640
   children {
    7
   }
   inputs {
    ConnectionClass "10:0" {
     id 10
     port 0
    }
   }
  }
  IOPItemOpModuloClass {
   id 9
   name "Half step"
   tl 160 -496
   children {
    11
   }
   inputs {
    ConnectionClass "18:0" {
     id 18
     port 0
    }
    ConnectionClass "12:1" {
     id 12
     port 1
    }
   }
   Divisor 2
  }
  IOPItemOpConvertorClass {
   id 7
   name "Player level"
   tl 352 -736
   children {
    4
   }
   inputs {
    ConnectionClass connection {
     id 8
     port 0
    }
   }
   Default 1
   Intervals {
    IOPItemOpConvertorRange "0" {
     min 255.7500000000
     max 256.2500000000
     "out" 0.000000
    }
    IOPItemOpConvertorRange "1" {
     min 256.7500000000
     max 257.2500000000
     "out" 0.010000
    }
    IOPItemOpConvertorRange "2" {
     min 257.7500000000
     max 258.2500000000
     "out" 0.020000
    }
    IOPItemOpConvertorRange "3" {
     min 258.7500000000
     max 259.2500000000
     "out" 0.030000
    }
    IOPItemOpConvertorRange "4" {
     min 259.7500000000
     max 260.2500000000
     "out" 0.040000
    }
    IOPItemOpConvertorRange "5" {
     min 260.7500000000
     max 261.2500000000
     "out" 0.050000
    }
    IOPItemOpConvertorRange "6" {
     min 261.7500000000
     max 262.2500000000
     "out" 0.060000
    }
    IOPItemOpConvertorRange "7" {
     min 262.7500000000
     max 263.2500000000
     "out" 0.070000
    }
    IOPItemOpConvertorRange "8" {
     min 263.7500000000
     max 264.2500000000
     "out" 0.080000
    }
    IOPItemOpConvertorRange "9" {
     min 264.7500000000
     max 265.2500000000
     "out" 0.090000
    }
    IOPItemOpConvertorRange "10" {
     min 265.7500000000
     max 266.2500000000
     "out" 0.100000
    }
    IOPItemOpConvertorRange "11" {
     min 266.7500000000
     max 267.2500000000
     "out" 0.110000
    }
    IOPItemOpConvertorRange "12" {
     min 267.7500000000
     max 268.2500000000
     "out" 0.120000
    }
    IOPItemOpConvertorRange "13" {
     min 268.7500000000
     max 269.2500000000
     "out" 0.130000
    }
    IOPItemOpConvertorRange "14" {
     min 269.7500000000
     max 270.2500000000
     "out" 0.140000
    }
    IOPItemOpConvertorRange "15" {
     min 270.7500000000
     max 271.2500000000
     "out" 0.150000
    }
    IOPItemOpConvertorRange "16" {
     min 271.7500000000
     max 272.2500000000
     "out" 0.160000
    }
    IOPItemOpConvertorRange "17" {
     min 272.7500000000
     max 273.2500000000
     "out" 0.170000
    }
    IOPItemOpConvertorRange "18" {
     min 273.7500000000
     max 274.2500000000
     "out" 0.180000
    }
    IOPItemOpConvertorRange "19" {
     min 274.7500000000
     max 275.2500000000
     "out" 0.190000
    }
    IOPItemOpConvertorRange "20" {
     min 275.7500000000
     max 276.2500000000
     "out" 0.200000
    }
    IOPItemOpConvertorRange "21" {
     min 276.7500000000
     max 277.2500000000
     "out" 0.210000
    }
    IOPItemOpConvertorRange "22" {
     min 277.7500000000
     max 278.2500000000
     "out" 0.220000
    }
    IOPItemOpConvertorRange "23" {
     min 278.7500000000
     max 279.2500000000
     "out" 0.230000
    }
    IOPItemOpConvertorRange "24" {
     min 279.7500000000
     max 280.2500000000
     "out" 0.240000
    }
    IOPItemOpConvertorRange "25" {
     min 280.7500000000
     max 281.2500000000
     "out" 0.250000
    }
    IOPItemOpConvertorRange "26" {
     min 281.7500000000
     max 282.2500000000
     "out" 0.260000
    }
    IOPItemOpConvertorRange "27" {
     min 282.7500000000
     max 283.2500000000
     "out" 0.270000
    }
    IOPItemOpConvertorRange "28" {
     min 283.7500000000
     max 284.2500000000
     "out" 0.280000
    }
    IOPItemOpConvertorRange "29" {
     min 284.7500000000
     max 285.2500000000
     "out" 0.290000
    }
    IOPItemOpConvertorRange "30" {
     min 285.7500000000
     max 286.2500000000
     "out" 0.300000
    }
    IOPItemOpConvertorRange "31" {
     min 286.7500000000
     max 287.2500000000
     "out" 0.310000
    }
    IOPItemOpConvertorRange "32" {
     min 287.7500000000
     max 288.2500000000
     "out" 0.320000
    }
    IOPItemOpConvertorRange "33" {
     min 288.7500000000
     max 289.2500000000
     "out" 0.330000
    }
    IOPItemOpConvertorRange "34" {
     min 289.7500000000
     max 290.2500000000
     "out" 0.340000
    }
    IOPItemOpConvertorRange "35" {
     min 290.7500000000
     max 291.2500000000
     "out" 0.350000
    }
    IOPItemOpConvertorRange "36" {
     min 291.7500000000
     max 292.2500000000
     "out" 0.360000
    }
    IOPItemOpConvertorRange "37" {
     min 292.7500000000
     max 293.2500000000
     "out" 0.370000
    }
    IOPItemOpConvertorRange "38" {
     min 293.7500000000
     max 294.2500000000
     "out" 0.380000
    }
    IOPItemOpConvertorRange "39" {
     min 294.7500000000
     max 295.2500000000
     "out" 0.390000
    }
    IOPItemOpConvertorRange "40" {
     min 295.7500000000
     max 296.2500000000
     "out" 0.400000
    }
    IOPItemOpConvertorRange "41" {
     min 296.7500000000
     max 297.2500000000
     "out" 0.410000
    }
    IOPItemOpConvertorRange "42" {
     min 297.7500000000
     max 298.2500000000
     "out" 0.420000
    }
    IOPItemOpConvertorRange "43" {
     min 298.7500000000
     max 299.2500000000
     "out" 0.430000
    }
    IOPItemOpConvertorRange "44" {
     min 299.7500000000
     max 300.2500000000
     "out" 0.440000
    }
    IOPItemOpConvertorRange "45" {
     min 300.7500000000
     max 301.2500000000
     "out" 0.450000
    }
    IOPItemOpConvertorRange "46" {
     min 301.7500000000
     max 302.2500000000
     "out" 0.460000
    }
    IOPItemOpConvertorRange "47" {
     min 302.7500000000
     max 303.2500000000
     "out" 0.470000
    }
    IOPItemOpConvertorRange "48" {
     min 303.7500000000
     max 304.2500000000
     "out" 0.480000
    }
    IOPItemOpConvertorRange "49" {
     min 304.7500000000
     max 305.2500000000
     "out" 0.490000
    }
    IOPItemOpConvertorRange "50" {
     min 305.7500000000
     max 306.2500000000
     "out" 0.500000
    }
    IOPItemOpConvertorRange "51" {
     min 306.7500000000
     max 307.2500000000
     "out" 0.510000
    }
    IOPItemOpConvertorRange "52" {
     min 307.7500000000
     max 308.2500000000
     "out" 0.520000
    }
    IOPItemOpConvertorRange "53" {
     min 308.7500000000
     max 309.2500000000
     "out" 0.530000
    }
    IOPItemOpConvertorRange "54" {
     min 309.7500000000
     max 310.2500000000
     "out" 0.540000
    }
    IOPItemOpConvertorRange "55" {
     min 310.7500000000
     max 311.2500000000
     "out" 0.550000
    }
    IOPItemOpConvertorRange "56" {
     min 311.7500000000
     max 312.2500000000
     "out" 0.560000
    }
    IOPItemOpConvertorRange "57" {
     min 312.7500000000
     max 313.2500000000
     "out" 0.570000
    }
    IOPItemOpConvertorRange "58" {
     min 313.7500000000
     max 314.2500000000
     "out" 0.580000
    }
    IOPItemOpConvertorRange "59" {
     min 314.7500000000
     max 315.2500000000
     "out" 0.590000
    }
    IOPItemOpConvertorRange "60" {
     min 315.7500000000
     max 316.2500000000
     "out" 0.600000
    }
    IOPItemOpConvertorRange "61" {
     min 316.7500000000
     max 317.2500000000
     "out" 0.610000
    }
    IOPItemOpConvertorRange "62" {
     min 317.7500000000
     max 318.2500000000
     "out" 0.620000
    }
    IOPItemOpConvertorRange "63" {
     min 318.7500000000
     max 319.2500000000
     "out" 0.630000
    }
    IOPItemOpConvertorRange "64" {
     min 319.7500000000
     max 320.2500000000
     "out" 0.640000
    }
    IOPItemOpConvertorRange "65" {
     min 320.7500000000
     max 321.2500000000
     "out" 0.650000
    }
    IOPItemOpConvertorRange "66" {
     min 321.7500000000
     max 322.2500000000
     "out" 0.660000
    }
    IOPItemOpConvertorRange "67" {
     min 322.7500000000
     max 323.2500000000
     "out" 0.670000
    }
    IOPItemOpConvertorRange "68" {
     min 323.7500000000
     max 324.2500000000
     "out" 0.680000
    }
    IOPItemOpConvertorRange "69" {
     min 324.7500000000
     max 325.2500000000
     "out" 0.690000
    }
    IOPItemOpConvertorRange "70" {
     min 325.7500000000
     max 326.2500000000
     "out" 0.700000
    }
    IOPItemOpConvertorRange "71" {
     min 326.7500000000
     max 327.2500000000
     "out" 0.710000
    }
    IOPItemOpConvertorRange "72" {
     min 327.7500000000
     max 328.2500000000
     "out" 0.720000
    }
    IOPItemOpConvertorRange "73" {
     min 328.7500000000
     max 329.2500000000
     "out" 0.730000
    }
    IOPItemOpConvertorRange "74" {
     min 329.7500000000
     max 330.2500000000
     "out" 0.740000
    }
    IOPItemOpConvertorRange "75" {
     min 330.7500000000
     max 331.2500000000
     "out" 0.750000
    }
    IOPItemOpConvertorRange "76" {
     min 331.7500000000
     max 332.2500000000
     "out" 0.760000
    }
    IOPItemOpConvertorRange "77" {
     min 332.7500000000
     max 333.2500000000
     "out" 0.770000
    }
    IOPItemOpConvertorRange "78" {
     min 333.7500000000
     max 334.2500000000
     "out" 0.780000
    }
    IOPItemOpConvertorRange "79" {
     min 334.7500000000
     max 335.2500000000
     "out" 0.790000
    }
    IOPItemOpConvertorRange "80" {
     min 335.7500000000
     max 336.2500000000
     "out" 0.800000
    }
    IOPItemOpConvertorRange "81" {
     min 336.7500000000
     max 337.2500000000
     "out" 0.810000
    }
    IOPItemOpConvertorRange "82" {
     min 337.7500000000
     max 338.2500000000
     "out" 0.820000
    }
    IOPItemOpConvertorRange "83" {
     min 338.7500000000
     max 339.2500000000
     "out" 0.830000
    }
    IOPItemOpConvertorRange "84" {
     min 339.7500000000
     max 340.2500000000
     "out" 0.840000
    }
    IOPItemOpConvertorRange "85" {
     min 340.7500000000
     max 341.2500000000
     "out" 0.850000
    }
    IOPItemOpConvertorRange "86" {
     min 341.7500000000
     max 342.2500000000
     "out" 0.860000
    }
    IOPItemOpConvertorRange "87" {
     min 342.7500000000
     max 343.2500000000
     "out" 0.870000
    }
    IOPItemOpConvertorRange "88" {
     min 343.7500000000
     max 344.2500000000
     "out" 0.880000
    }
    IOPItemOpConvertorRange "89" {
     min 344.7500000000
     max 345.2500000000
     "out" 0.890000
    }
    IOPItemOpConvertorRange "90" {
     min 345.7500000000
     max 346.2500000000
     "out" 0.900000
    }
    IOPItemOpConvertorRange "91" {
     min 346.7500000000
     max 347.2500000000
     "out" 0.910000
    }
    IOPItemOpConvertorRange "92" {
     min 347.7500000000
     max 348.2500000000
     "out" 0.920000
    }
    IOPItemOpConvertorRange "93" {
     min 348.7500000000
     max 349.2500000000
     "out" 0.930000
    }
    IOPItemOpConvertorRange "94" {
     min 349.7500000000
     max 350.2500000000
     "out" 0.940000
    }
    IOPItemOpConvertorRange "95" {
     min 350.7500000000
     max 351.2500000000
     "out" 0.950000
    }
    IOPItemOpConvertorRange "96" {
     min 351.7500000000
     max 352.2500000000
     "out" 0.960000
    }
    IOPItemOpConvertorRange "97" {
     min 352.7500000000
     max 353.2500000000
     "out" 0.970000
    }
    IOPItemOpConvertorRange "98" {
     min 353.7500000000
     max 354.2500000000
     "out" 0.980000
    }
    IOPItemOpConvertorRange "99" {
     min 354.7500000000
     max 355.2500000000
     "out" 0.990000
    }
    IOPItemOpConvertorRange "100" {
     min 355.7500000000
     max 356.2500000000
     "out" 1.000000
    }
    IOPItemOpConvertorRange "101" {
     min 356.7500000000
     max 357.2500000000
     "out" 1.010000
    }
    IOPItemOpConvertorRange "102" {
     min 357.7500000000
     max 358.2500000000
     "out" 1.020000
    }
    IOPItemOpConvertorRange "103" {
     min 358.7500000000
     max 359.2500000000
     "out" 1.030000
    }
    IOPItemOpConvertorRange "104" {
     min 359.7500000000
     max 360.2500000000
     "out" 1.040000
    }
    IOPItemOpConvertorRange "105" {
     min 360.7500000000
     max 361.2500000000
     "out" 1.050000
    }
    IOPItemOpConvertorRange "106" {
     min 361.7500000000
     max 362.2500000000
     "out" 1.060000
    }
    IOPItemOpConvertorRange "107" {
     min 362.7500000000
     max 363.2500000000
     "out" 1.070000
    }
    IOPItemOpConvertorRange "108" {
     min 363.7500000000
     max 364.2500000000
     "out" 1.080000
    }
    IOPItemOpConvertorRange "109" {
     min 364.7500000000
     max 365.2500000000
     "out" 1.090000
    }
    IOPItemOpConvertorRange "110" {
     min 365.7500000000
     max 366.2500000000
     "out" 1.100000
    }
    IOPItemOpConvertorRange "111" {
     min 366.7500000000
     max 367.2500000000
     "out" 1.110000
    }
    IOPItemOpConvertorRange "112" {
     min 367.7500000000
     max 368.2500000000
     "out" 1.120000
    }
    IOPItemOpConvertorRange "113" {
     min 368.7500000000
     max 369.2500000000
     "out" 1.130000
    }
    IOPItemOpConvertorRange "114" {
     min 369.7500000000
     max 370.2500000000
     "out" 1.140000
    }
    IOPItemOpConvertorRange "115" {
     min 370.7500000000
     max 371.2500000000
     "out" 1.150000
    }
    IOPItemOpConvertorRange "116" {
     min 371.7500000000
     max 372.2500000000
     "out" 1.160000
    }
    IOPItemOpConvertorRange "117" {
     min 372.7500000000
     max 373.2500000000
     "out" 1.170000
    }
    IOPItemOpConvertorRange "118" {
     min 373.7500000000
     max 374.2500000000
     "out" 1.180000
    }
    IOPItemOpConvertorRange "119" {
     min 374.7500000000
     max 375.2500000000
     "out" 1.190000
    }
    IOPItemOpConvertorRange "120" {
     min 375.7500000000
     max 376.2500000000
     "out" 1.200000
    }
    IOPItemOpConvertorRange "121" {
     min 376.7500000000
     max 377.2500000000
     "out" 1.210000
    }
    IOPItemOpConvertorRange "122" {
     min 377.7500000000
     max 378.2500000000
     "out" 1.220000
    }
    IOPItemOpConvertorRange "123" {
     min 378.7500000000
     max 379.2500000000
     "out" 1.230000
    }
    IOPItemOpConvertorRange "124" {
     min 379.7500000000
     max 380.2500000000
     "out" 1.240000
    }
    IOPItemOpConvertorRange "125" {
     min 380.7500000000
     max 381.2500000000
     "out" 1.250000
    }
    IOPItemOpConvertorRange "126" {
     min 381.7500000000
     max 382.2500000000
     "out" 1.260000
    }
    IOPItemOpConvertorRange "127" {
     min 382.7500000000
     max 383.2500000000
     "out" 1.270000
    }
    IOPItemOpConvertorRange "128" {
     min 383.7500000000
     max 384.2500000000
     "out" 1.280000
    }
    IOPItemOpConvertorRange "129" {
     min 384.7500000000
     max 385.2500000000
     "out" 1.290000
    }
    IOPItemOpConvertorRange "130" {
     min 385.7500000000
     max 386.2500000000
     "out" 1.300000
    }
    IOPItemOpConvertorRange "131" {
     min 386.7500000000
     max 387.2500000000
     "out" 1.310000
    }
    IOPItemOpConvertorRange "132" {
     min 387.7500000000
     max 388.2500000000
     "out" 1.320000
    }
    IOPItemOpConvertorRange "133" {
     min 388.7500000000
     max 389.2500000000
     "out" 1.330000
    }
    IOPItemOpConvertorRange "134" {
     min 389.7500000000
     max 390.2500000000
     "out" 1.340000
    }
    IOPItemOpConvertorRange "135" {
     min 390.7500000000
     max 391.2500000000
     "out" 1.350000
    }
    IOPItemOpConvertorRange "136" {
     min 391.7500000000
     max 392.2500000000
     "out" 1.360000
    }
    IOPItemOpConvertorRange "137" {
     min 392.7500000000
     max 393.2500000000
     "out" 1.370000
    }
    IOPItemOpConvertorRange "138" {
     min 393.7500000000
     max 394.2500000000
     "out" 1.380000
    }
    IOPItemOpConvertorRange "139" {
     min 394.7500000000
     max 395.2500000000
     "out" 1.390000
    }
    IOPItemOpConvertorRange "140" {
     min 395.7500000000
     max 396.2500000000
     "out" 1.400000
    }
    IOPItemOpConvertorRange "141" {
     min 396.7500000000
     max 397.2500000000
     "out" 1.410000
    }
    IOPItemOpConvertorRange "142" {
     min 397.7500000000
     max 398.2500000000
     "out" 1.420000
    }
    IOPItemOpConvertorRange "143" {
     min 398.7500000000
     max 399.2500000000
     "out" 1.430000
    }
    IOPItemOpConvertorRange "144" {
     min 399.7500000000
     max 400.2500000000
     "out" 1.440000
    }
    IOPItemOpConvertorRange "145" {
     min 400.7500000000
     max 401.2500000000
     "out" 1.450000
    }
    IOPItemOpConvertorRange "146" {
     min 401.7500000000
     max 402.2500000000
     "out" 1.460000
    }
    IOPItemOpConvertorRange "147" {
     min 402.7500000000
     max 403.2500000000
     "out" 1.470000
    }
    IOPItemOpConvertorRange "148" {
     min 403.7500000000
     max 404.2500000000
     "out" 1.480000
    }
    IOPItemOpConvertorRange "149" {
     min 404.7500000000
     max 405.2500000000
     "out" 1.490000
    }
    IOPItemOpConvertorRange "150" {
     min 405.7500000000
     max 406.2500000000
     "out" 1.500000
    }
    IOPItemOpConvertorRange "151" {
     min 406.7500000000
     max 407.2500000000
     "out" 1.510000
    }
    IOPItemOpConvertorRange "152" {
     min 407.7500000000
     max 408.2500000000
     "out" 1.520000
    }
    IOPItemOpConvertorRange "153" {
     min 408.7500000000
     max 409.2500000000
     "out" 1.530000
    }
    IOPItemOpConvertorRange "154" {
     min 409.7500000000
     max 410.2500000000
     "out" 1.540000
    }
    IOPItemOpConvertorRange "155" {
     min 410.7500000000
     max 411.2500000000
     "out" 1.550000
    }
    IOPItemOpConvertorRange "156" {
     min 411.7500000000
     max 412.2500000000
     "out" 1.560000
    }
    IOPItemOpConvertorRange "157" {
     min 412.7500000000
     max 413.2500000000
     "out" 1.570000
    }
    IOPItemOpConvertorRange "158" {
     min 413.7500000000
     max 414.2500000000
     "out" 1.580000
    }
    IOPItemOpConvertorRange "159" {
     min 414.7500000000
     max 415.2500000000
     "out" 1.590000
    }
    IOPItemOpConvertorRange "160" {
     min 415.7500000000
     max 416.2500000000
     "out" 1.600000
    }
    IOPItemOpConvertorRange "161" {
     min 416.7500000000
     max 417.2500000000
     "out" 1.610000
    }
    IOPItemOpConvertorRange "162" {
     min 417.7500000000
     max 418.2500000000
     "out" 1.620000
    }
    IOPItemOpConvertorRange "163" {
     min 418.7500000000
     max 419.2500000000
     "out" 1.630000
    }
    IOPItemOpConvertorRange "164" {
     min 419.7500000000
     max 420.2500000000
     "out" 1.640000
    }
    IOPItemOpConvertorRange "165" {
     min 420.7500000000
     max 421.2500000000
     "out" 1.650000
    }
    IOPItemOpConvertorRange "166" {
     min 421.7500000000
     max 422.2500000000
     "out" 1.660000
    }
    IOPItemOpConvertorRange "167" {
     min 422.7500000000
     max 423.2500000000
     "out" 1.670000
    }
    IOPItemOpConvertorRange "168" {
     min 423.7500000000
     max 424.2500000000
     "out" 1.680000
    }
    IOPItemOpConvertorRange "169" {
     min 424.7500000000
     max 425.2500000000
     "out" 1.690000
    }
    IOPItemOpConvertorRange "170" {
     min 425.7500000000
     max 426.2500000000
     "out" 1.700000
    }
    IOPItemOpConvertorRange "171" {
     min 426.7500000000
     max 427.2500000000
     "out" 1.710000
    }
    IOPItemOpConvertorRange "172" {
     min 427.7500000000
     max 428.2500000000
     "out" 1.720000
    }
    IOPItemOpConvertorRange "173" {
     min 428.7500000000
     max 429.2500000000
     "out" 1.730000
    }
    IOPItemOpConvertorRange "174" {
     min 429.7500000000
     max 430.2500000000
     "out" 1.740000
    }
    IOPItemOpConvertorRange "175" {
     min 430.7500000000
     max 431.2500000000
     "out" 1.750000
    }
    IOPItemOpConvertorRange "176" {
     min 431.7500000000
     max 432.2500000000
     "out" 1.760000
    }
    IOPItemOpConvertorRange "177" {
     min 432.7500000000
     max 433.2500000000
     "out" 1.770000
    }
    IOPItemOpConvertorRange "178" {
     min 433.7500000000
     max 434.2500000000
     "out" 1.780000
    }
    IOPItemOpConvertorRange "179" {
     min 434.7500000000
     max 435.2500000000
     "out" 1.790000
    }
    IOPItemOpConvertorRange "180" {
     min 435.7500000000
     max 436.2500000000
     "out" 1.800000
    }
    IOPItemOpConvertorRange "181" {
     min 436.7500000000
     max 437.2500000000
     "out" 1.810000
    }
    IOPItemOpConvertorRange "182" {
     min 437.7500000000
     max 438.2500000000
     "out" 1.820000
    }
    IOPItemOpConvertorRange "183" {
     min 438.7500000000
     max 439.2500000000
     "out" 1.830000
    }
    IOPItemOpConvertorRange "184" {
     min 439.7500000000
     max 440.2500000000
     "out" 1.840000
    }
    IOPItemOpConvertorRange "185" {
     min 440.7500000000
     max 441.2500000000
     "out" 1.850000
    }
    IOPItemOpConvertorRange "186" {
     min 441.7500000000
     max 442.2500000000
     "out" 1.860000
    }
    IOPItemOpConvertorRange "187" {
     min 442.7500000000
     max 443.2500000000
     "out" 1.870000
    }
    IOPItemOpConvertorRange "188" {
     min 443.7500000000
     max 444.2500000000
     "out" 1.880000
    }
    IOPItemOpConvertorRange "189" {
     min 444.7500000000
     max 445.2500000000
     "out" 1.890000
    }
    IOPItemOpConvertorRange "190" {
     min 445.7500000000
     max 446.2500000000
     "out" 1.900000
    }
    IOPItemOpConvertorRange "191" {
     min 446.7500000000
     max 447.2500000000
     "out" 1.910000
    }
    IOPItemOpConvertorRange "192" {
     min 447.7500000000
     max 448.2500000000
     "out" 1.920000
    }
    IOPItemOpConvertorRange "193" {
     min 448.7500000000
     max 449.2500000000
     "out" 1.930000
    }
    IOPItemOpConvertorRange "194" {
     min 449.7500000000
     max 450.2500000000
     "out" 1.940000
    }
    IOPItemOpConvertorRange "195" {
     min 450.7500000000
     max 451.2500000000
     "out" 1.950000
    }
    IOPItemOpConvertorRange "196" {
     min 451.7500000000
     max 452.2500000000
     "out" 1.960000
    }
    IOPItemOpConvertorRange "197" {
     min 452.7500000000
     max 453.2500000000
     "out" 1.970000
    }
    IOPItemOpConvertorRange "198" {
     min 453.7500000000
     max 454.2500000000
     "out" 1.980000
    }
    IOPItemOpConvertorRange "199" {
     min 454.7500000000
     max 455.2500000000
     "out" 1.990000
    }
    IOPItemOpConvertorRange "200" {
     min 455.7500000000
     max 456.2500000000
     "out" 2.000000
    }
    IOPItemOpConvertorRange "201" {
     min 456.7500000000
     max 457.2500000000
     "out" 2.010000
    }
    IOPItemOpConvertorRange "202" {
     min 457.7500000000
     max 458.2500000000
     "out" 2.020000
    }
    IOPItemOpConvertorRange "203" {
     min 458.7500000000
     max 459.2500000000
     "out" 2.030000
    }
    IOPItemOpConvertorRange "204" {
     min 459.7500000000
     max 460.2500000000
     "out" 2.040000
    }
    IOPItemOpConvertorRange "205" {
     min 460.7500000000
     max 461.2500000000
     "out" 2.050000
    }
    IOPItemOpConvertorRange "206" {
     min 461.7500000000
     max 462.2500000000
     "out" 2.060000
    }
    IOPItemOpConvertorRange "207" {
     min 462.7500000000
     max 463.2500000000
     "out" 2.070000
    }
    IOPItemOpConvertorRange "208" {
     min 463.7500000000
     max 464.2500000000
     "out" 2.080000
    }
    IOPItemOpConvertorRange "209" {
     min 464.7500000000
     max 465.2500000000
     "out" 2.090000
    }
    IOPItemOpConvertorRange "210" {
     min 465.7500000000
     max 466.2500000000
     "out" 2.100000
    }
    IOPItemOpConvertorRange "211" {
     min 466.7500000000
     max 467.2500000000
     "out" 2.110000
    }
    IOPItemOpConvertorRange "212" {
     min 467.7500000000
     max 468.2500000000
     "out" 2.120000
    }
    IOPItemOpConvertorRange "213" {
     min 468.7500000000
     max 469.2500000000
     "out" 2.130000
    }
    IOPItemOpConvertorRange "214" {
     min 469.7500000000
     max 470.2500000000
     "out" 2.140000
    }
    IOPItemOpConvertorRange "215" {
     min 470.7500000000
     max 471.2500000000
     "out" 2.150000
    }
    IOPItemOpConvertorRange "216" {
     min 471.7500000000
     max 472.2500000000
     "out" 2.160000
    }
    IOPItemOpConvertorRange "217" {
     min 472.7500000000
     max 473.2500000000
     "out" 2.170000
    }
    IOPItemOpConvertorRange "218" {
     min 473.7500000000
     max 474.2500000000
     "out" 2.180000
    }
    IOPItemOpConvertorRange "219" {
     min 474.7500000000
     max 475.2500000000
     "out" 2.190000
    }
    IOPItemOpConvertorRange "220" {
     min 475.7500000000
     max 476.2500000000
     "out" 2.200000
    }
    IOPItemOpConvertorRange "221" {
     min 476.7500000000
     max 477.2500000000
     "out" 2.210000
    }
    IOPItemOpConvertorRange "222" {
     min 477.7500000000
     max 478.2500000000
     "out" 2.220000
    }
    IOPItemOpConvertorRange "223" {
     min 478.7500000000
     max 479.2500000000
     "out" 2.230000
    }
    IOPItemOpConvertorRange "224" {
     min 479.7500000000
     max 480.2500000000
     "out" 2.240000
    }
    IOPItemOpConvertorRange "225" {
     min 480.7500000000
     max 481.2500000000
     "out" 2.250000
    }
    IOPItemOpConvertorRange "226" {
     min 481.7500000000
     max 482.2500000000
     "out" 2.260000
    }
    IOPItemOpConvertorRange "227" {
     min 482.7500000000
     max 483.2500000000
     "out" 2.270000
    }
    IOPItemOpConvertorRange "228" {
     min 483.7500000000
     max 484.2500000000
     "out" 2.280000
    }
    IOPItemOpConvertorRange "229" {
     min 484.7500000000
     max 485.2500000000
     "out" 2.290000
    }
    IOPItemOpConvertorRange "230" {
     min 485.7500000000
     max 486.2500000000
     "out" 2.300000
    }
    IOPItemOpConvertorRange "231" {
     min 486.7500000000
     max 487.2500000000
     "out" 2.310000
    }
    IOPItemOpConvertorRange "232" {
     min 487.7500000000
     max 488.2500000000
     "out" 2.320000
    }
    IOPItemOpConvertorRange "233" {
     min 488.7500000000
     max 489.2500000000
     "out" 2.330000
    }
    IOPItemOpConvertorRange "234" {
     min 489.7500000000
     max 490.2500000000
     "out" 2.340000
    }
    IOPItemOpConvertorRange "235" {
     min 490.7500000000
     max 491.2500000000
     "out" 2.350000
    }
    IOPItemOpConvertorRange "236" {
     min 491.7500000000
     max 492.2500000000
     "out" 2.360000
    }
    IOPItemOpConvertorRange "237" {
     min 492.7500000000
     max 493.2500000000
     "out" 2.370000
    }
    IOPItemOpConvertorRange "238" {
     min 493.7500000000
     max 494.2500000000
     "out" 2.380000
    }
    IOPItemOpConvertorRange "239" {
     min 494.7500000000
     max 495.2500000000
     "out" 2.390000
    }
    IOPItemOpConvertorRange "240" {
     min 495.7500000000
     max 496.2500000000
     "out" 2.400000
    }
    IOPItemOpConvertorRange "241" {
     min 496.7500000000
     max 497.2500000000
     "out" 2.410000
    }
    IOPItemOpConvertorRange "242" {
     min 497.7500000000
     max 498.2500000000
     "out" 2.420000
    }
    IOPItemOpConvertorRange "243" {
     min 498.7500000000
     max 499.2500000000
     "out" 2.430000
    }
    IOPItemOpConvertorRange "244" {
     min 499.7500000000
     max 500.2500000000
     "out" 2.440000
    }
    IOPItemOpConvertorRange "245" {
     min 500.7500000000
     max 501.2500000000
     "out" 2.450000
    }
    IOPItemOpConvertorRange "246" {
     min 501.7500000000
     max 502.2500000000
     "out" 2.460000
    }
    IOPItemOpConvertorRange "247" {
     min 502.7500000000
     max 503.2500000000
     "out" 2.470000
    }
    IOPItemOpConvertorRange "248" {
     min 503.7500000000
     max 504.2500000000
     "out" 2.480000
    }
    IOPItemOpConvertorRange "249" {
     min 504.7500000000
     max 505.2500000000
     "out" 2.490000
    }
    IOPItemOpConvertorRange "250" {
     min 505.7500000000
     max 506.2500000000
     "out" 2.500000
    }
    IOPItemOpConvertorRange "251" {
     min 506.7500000000
     max 507.2500000000
     "out" 2.510000
    }
    IOPItemOpConvertorRange "252" {
     min 507.7500000000
     max 508.2500000000
     "out" 2.520000
    }
    IOPItemOpConvertorRange "253" {
     min 508.7500000000
     max 509.2500000000
     "out" 2.530000
    }
    IOPItemOpConvertorRange "254" {
     min 509.7500000000
     max 510.2500000000
     "out" 2.540000
    }
    IOPItemOpConvertorRange "255" {
     min 510.7500000000
     max 511.2500000000
     "out" 2.550000
    }
    IOPItemOpConvertorRange "256" {
     min 511.7500000000
     max 512.2500000000
     "out" 2.560000
    }
    IOPItemOpConvertorRange "257" {
     min 512.7500000000
     max 513.2500000000
     "out" 2.570000
    }
    IOPItemOpConvertorRange "258" {
     min 513.7500000000
     max 514.2500000000
     "out" 2.580000
    }
    IOPItemOpConvertorRange "259" {
     min 514.7500000000
     max 515.2500000000
     "out" 2.590000
    }
    IOPItemOpConvertorRange "260" {
     min 515.7500000000
     max 516.2500000000
     "out" 2.600000
    }
    IOPItemOpConvertorRange "261" {
     min 516.7500000000
     max 517.2500000000
     "out" 2.610000
    }
    IOPItemOpConvertorRange "262" {
     min 517.7500000000
     max 518.2500000000
     "out" 2.620000
    }
    IOPItemOpConvertorRange "263" {
     min 518.7500000000
     max 519.2500000000
     "out" 2.630000
    }
    IOPItemOpConvertorRange "264" {
     min 519.7500000000
     max 520.2500000000
     "out" 2.640000
    }
    IOPItemOpConvertorRange "265" {
     min 520.7500000000
     max 521.2500000000
     "out" 2.650000
    }
    IOPItemOpConvertorRange "266" {
     min 521.7500000000
     max 522.2500000000
     "out" 2.660000
    }
    IOPItemOpConvertorRange "267" {
     min 522.7500000000
     max 523.2500000000
     "out" 2.670000
    }
    IOPItemOpConvertorRange "268" {
     min 523.7500000000
     max 524.2500000000
     "out" 2.680000
    }
    IOPItemOpConvertorRange "269" {
     min 524.7500000000
     max 525.2500000000
     "out" 2.690000
    }
    IOPItemOpConvertorRange "270" {
     min 525.7500000000
     max 526.2500000000
     "out" 2.700000
    }
    IOPItemOpConvertorRange "271" {
     min 526.7500000000
     max 527.2500000000
     "out" 2.710000
    }
    IOPItemOpConvertorRange "272" {
     min 527.7500000000
     max 528.2500000000
     "out" 2.720000
    }
    IOPItemOpConvertorRange "273" {
     min 528.7500000000
     max 529.2500000000
     "out" 2.730000
    }
    IOPItemOpConvertorRange "274" {
     min 529.7500000000
     max 530.2500000000
     "out" 2.740000
    }
    IOPItemOpConvertorRange "275" {
     min 530.7500000000
     max 531.2500000000
     "out" 2.750000
    }
    IOPItemOpConvertorRange "276" {
     min 531.7500000000
     max 532.2500000000
     "out" 2.760000
    }
    IOPItemOpConvertorRange "277" {
     min 532.7500000000
     max 533.2500000000
     "out" 2.770000
    }
    IOPItemOpConvertorRange "278" {
     min 533.7500000000
     max 534.2500000000
     "out" 2.780000
    }
    IOPItemOpConvertorRange "279" {
     min 534.7500000000
     max 535.2500000000
     "out" 2.790000
    }
    IOPItemOpConvertorRange "280" {
     min 535.7500000000
     max 536.2500000000
     "out" 2.800000
    }
    IOPItemOpConvertorRange "281" {
     min 536.7500000000
     max 537.2500000000
     "out" 2.810000
    }
    IOPItemOpConvertorRange "282" {
     min 537.7500000000
     max 538.2500000000
     "out" 2.820000
    }
    IOPItemOpConvertorRange "283" {
     min 538.7500000000
     max 539.2500000000
     "out" 2.830000
    }
    IOPItemOpConvertorRange "284" {
     min 539.7500000000
     max 540.2500000000
     "out" 2.840000
    }
    IOPItemOpConvertorRange "285" {
     min 540.7500000000
     max 541.2500000000
     "out" 2.850000
    }
    IOPItemOpConvertorRange "286" {
     min 541.7500000000
     max 542.2500000000
     "out" 2.860000
    }
    IOPItemOpConvertorRange "287" {
     min 542.7500000000
     max 543.2500000000
     "out" 2.870000
    }
    IOPItemOpConvertorRange "288" {
     min 543.7500000000
     max 544.2500000000
     "out" 2.880000
    }
    IOPItemOpConvertorRange "289" {
     min 544.7500000000
     max 545.2500000000
     "out" 2.890000
    }
    IOPItemOpConvertorRange "290" {
     min 545.7500000000
     max 546.2500000000
     "out" 2.900000
    }
    IOPItemOpConvertorRange "291" {
     min 546.7500000000
     max 547.2500000000
     "out" 2.910000
    }
    IOPItemOpConvertorRange "292" {
     min 547.7500000000
     max 548.2500000000
     "out" 2.920000
    }
    IOPItemOpConvertorRange "293" {
     min 548.7500000000
     max 549.2500000000
     "out" 2.930000
    }
    IOPItemOpConvertorRange "294" {
     min 549.7500000000
     max 550.2500000000
     "out" 2.940000
    }
    IOPItemOpConvertorRange "295" {
     min 550.7500000000
     max 551.2500000000
     "out" 2.950000
    }
    IOPItemOpConvertorRange "296" {
     min 551.7500000000
     max 552.2500000000
     "out" 2.960000
    }
    IOPItemOpConvertorRange "297" {
     min 552.7500000000
     max 553.2500000000
     "out" 2.970000
    }
    IOPItemOpConvertorRange "298" {
     min 553.7500000000
     max 554.2500000000
     "out" 2.980000
    }
    IOPItemOpConvertorRange "299" {
     min 554.7500000000
     max 555.2500000000
     "out" 2.990000
    }
    IOPItemOpConvertorRange "300" {
     min 555.7500000000
     max 556.2500000000
     "out" 3.000000
    }
    IOPItemOpConvertorRange "301" {
     min 556.7500000000
     max 557.2500000000
     "out" 3.010000
    }
    IOPItemOpConvertorRange "302" {
     min 557.7500000000
     max 558.2500000000
     "out" 3.020000
    }
    IOPItemOpConvertorRange "303" {
     min 558.7500000000
     max 559.2500000000
     "out" 3.030000
    }
    IOPItemOpConvertorRange "304" {
     min 559.7500000000
     max 560.2500000000
     "out" 3.040000
    }
    IOPItemOpConvertorRange "305" {
     min 560.7500000000
     max 561.2500000000
     "out" 3.050000
    }
    IOPItemOpConvertorRange "306" {
     min 561.7500000000
     max 562.2500000000
     "out" 3.060000
    }
    IOPItemOpConvertorRange "307" {
     min 562.7500000000
     max 563.2500000000
     "out" 3.070000
    }
    IOPItemOpConvertorRange "308" {
     min 563.7500000000
     max 564.2500000000
     "out" 3.080000
    }
    IOPItemOpConvertorRange "309" {
     min 564.7500000000
     max 565.2500000000
     "out" 3.090000
    }
    IOPItemOpConvertorRange "310" {
     min 565.7500000000
     max 566.2500000000
     "out" 3.100000
    }
    IOPItemOpConvertorRange "311" {
     min 566.7500000000
     max 567.2500000000
     "out" 3.110000
    }
    IOPItemOpConvertorRange "312" {
     min 567.7500000000
     max 568.2500000000
     "out" 3.120000
    }
    IOPItemOpConvertorRange "313" {
     min 568.7500000000
     max 569.2500000000
     "out" 3.130000
    }
    IOPItemOpConvertorRange "314" {
     min 569.7500000000
     max 570.2500000000
     "out" 3.140000
    }
    IOPItemOpConvertorRange "315" {
     min 570.7500000000
     max 571.2500000000
     "out" 3.150000
    }
    IOPItemOpConvertorRange "316" {
     min 571.7500000000
     max 572.2500000000
     "out" 3.160000
    }
    IOPItemOpConvertorRange "317" {
     min 572.7500000000
     max 573.2500000000
     "out" 3.170000
    }
    IOPItemOpConvertorRange "318" {
     min 573.7500000000
     max 574.2500000000
     "out" 3.180000
    }
    IOPItemOpConvertorRange "319" {
     min 574.7500000000
     max 575.2500000000
     "out" 3.190000
    }
    IOPItemOpConvertorRange "320" {
     min 575.7500000000
     max 576.2500000000
     "out" 3.200000
    }
    IOPItemOpConvertorRange "321" {
     min 576.7500000000
     max 577.2500000000
     "out" 3.210000
    }
    IOPItemOpConvertorRange "322" {
     min 577.7500000000
     max 578.2500000000
     "out" 3.220000
    }
    IOPItemOpConvertorRange "323" {
     min 578.7500000000
     max 579.2500000000
     "out" 3.230000
    }
    IOPItemOpConvertorRange "324" {
     min 579.7500000000
     max 580.2500000000
     "out" 3.240000
    }
    IOPItemOpConvertorRange "325" {
     min 580.7500000000
     max 581.2500000000
     "out" 3.250000
    }
    IOPItemOpConvertorRange "326" {
     min 581.7500000000
     max 582.2500000000
     "out" 3.260000
    }
    IOPItemOpConvertorRange "327" {
     min 582.7500000000
     max 583.2500000000
     "out" 3.270000
    }
    IOPItemOpConvertorRange "328" {
     min 583.7500000000
     max 584.2500000000
     "out" 3.280000
    }
    IOPItemOpConvertorRange "329" {
     min 584.7500000000
     max 585.2500000000
     "out" 3.290000
    }
    IOPItemOpConvertorRange "330" {
     min 585.7500000000
     max 586.2500000000
     "out" 3.300000
    }
    IOPItemOpConvertorRange "331" {
     min 586.7500000000
     max 587.2500000000
     "out" 3.310000
    }
    IOPItemOpConvertorRange "332" {
     min 587.7500000000
     max 588.2500000000
     "out" 3.320000
    }
    IOPItemOpConvertorRange "333" {
     min 588.7500000000
     max 589.2500000000
     "out" 3.330000
    }
    IOPItemOpConvertorRange "334" {
     min 589.7500000000
     max 590.2500000000
     "out" 3.340000
    }
    IOPItemOpConvertorRange "335" {
     min 590.7500000000
     max 591.2500000000
     "out" 3.350000
    }
    IOPItemOpConvertorRange "336" {
     min 591.7500000000
     max 592.2500000000
     "out" 3.360000
    }
    IOPItemOpConvertorRange "337" {
     min 592.7500000000
     max 593.2500000000
     "out" 3.370000
    }
    IOPItemOpConvertorRange "338" {
     min 593.7500000000
     max 594.2500000000
     "out" 3.380000
    }
    IOPItemOpConvertorRange "339" {
     min 594.7500000000
     max 595.2500000000
     "out" 3.390000
    }
    IOPItemOpConvertorRange "340" {
     min 595.7500000000
     max 596.2500000000
     "out" 3.400000
    }
    IOPItemOpConvertorRange "341" {
     min 596.7500000000
     max 597.2500000000
     "out" 3.410000
    }
    IOPItemOpConvertorRange "342" {
     min 597.7500000000
     max 598.2500000000
     "out" 3.420000
    }
    IOPItemOpConvertorRange "343" {
     min 598.7500000000
     max 599.2500000000
     "out" 3.430000
    }
    IOPItemOpConvertorRange "344" {
     min 599.7500000000
     max 600.2500000000
     "out" 3.440000
    }
    IOPItemOpConvertorRange "345" {
     min 600.7500000000
     max 601.2500000000
     "out" 3.450000
    }
    IOPItemOpConvertorRange "346" {
     min 601.7500000000
     max 602.2500000000
     "out" 3.460000
    }
    IOPItemOpConvertorRange "347" {
     min 602.7500000000
     max 603.2500000000
     "out" 3.470000
    }
    IOPItemOpConvertorRange "348" {
     min 603.7500000000
     max 604.2500000000
     "out" 3.480000
    }
    IOPItemOpConvertorRange "349" {
     min 604.7500000000
     max 605.2500000000
     "out" 3.490000
    }
    IOPItemOpConvertorRange "350" {
     min 605.7500000000
     max 606.2500000000
     "out" 3.500000
    }
    IOPItemOpConvertorRange "351" {
     min 606.7500000000
     max 607.2500000000
     "out" 3.510000
    }
    IOPItemOpConvertorRange "352" {
     min 607.7500000000
     max 608.2500000000
     "out" 3.520000
    }
    IOPItemOpConvertorRange "353" {
     min 608.7500000000
     max 609.2500000000
     "out" 3.530000
    }
    IOPItemOpConvertorRange "354" {
     min 609.7500000000
     max 610.2500000000
     "out" 3.540000
    }
    IOPItemOpConvertorRange "355" {
     min 610.7500000000
     max 611.2500000000
     "out" 3.550000
    }
    IOPItemOpConvertorRange "356" {
     min 611.7500000000
     max 612.2500000000
     "out" 3.560000
    }
    IOPItemOpConvertorRange "357" {
     min 612.7500000000
     max 613.2500000000
     "out" 3.570000
    }
    IOPItemOpConvertorRange "358" {
     min 613.7500000000
     max 614.2500000000
     "out" 3.580000
    }
    IOPItemOpConvertorRange "359" {
     min 614.7500000000
     max 615.2500000000
     "out" 3.590000
    }
    IOPItemOpConvertorRange "360" {
     min 615.7500000000
     max 616.2500000000
     "out" 3.600000
    }
    IOPItemOpConvertorRange "361" {
     min 616.7500000000
     max 617.2500000000
     "out" 3.610000
    }
    IOPItemOpConvertorRange "362" {
     min 617.7500000000
     max 618.2500000000
     "out" 3.620000
    }
    IOPItemOpConvertorRange "363" {
     min 618.7500000000
     max 619.2500000000
     "out" 3.630000
    }
    IOPItemOpConvertorRange "364" {
     min 619.7500000000
     max 620.2500000000
     "out" 3.640000
    }
    IOPItemOpConvertorRange "365" {
     min 620.7500000000
     max 621.2500000000
     "out" 3.650000
    }
    IOPItemOpConvertorRange "366" {
     min 621.7500000000
     max 622.2500000000
     "out" 3.660000
    }
    IOPItemOpConvertorRange "367" {
     min 622.7500000000
     max 623.2500000000
     "out" 3.670000
    }
    IOPItemOpConvertorRange "368" {
     min 623.7500000000
     max 624.2500000000
     "out" 3.680000
    }
    IOPItemOpConvertorRange "369" {
     min 624.7500000000
     max 625.2500000000
     "out" 3.690000
    }
    IOPItemOpConvertorRange "370" {
     min 625.7500000000
     max 626.2500000000
     "out" 3.700000
    }
    IOPItemOpConvertorRange "371" {
     min 626.7500000000
     max 627.2500000000
     "out" 3.710000
    }
    IOPItemOpConvertorRange "372" {
     min 627.7500000000
     max 628.2500000000
     "out" 3.720000
    }
    IOPItemOpConvertorRange "373" {
     min 628.7500000000
     max 629.2500000000
     "out" 3.730000
    }
    IOPItemOpConvertorRange "374" {
     min 629.7500000000
     max 630.2500000000
     "out" 3.740000
    }
    IOPItemOpConvertorRange "375" {
     min 630.7500000000
     max 631.2500000000
     "out" 3.750000
    }
    IOPItemOpConvertorRange "376" {
     min 631.7500000000
     max 632.2500000000
     "out" 3.760000
    }
    IOPItemOpConvertorRange "377" {
     min 632.7500000000
     max 633.2500000000
     "out" 3.770000
    }
    IOPItemOpConvertorRange "378" {
     min 633.7500000000
     max 634.2500000000
     "out" 3.780000
    }
    IOPItemOpConvertorRange "379" {
     min 634.7500000000
     max 635.2500000000
     "out" 3.790000
    }
    IOPItemOpConvertorRange "380" {
     min 635.7500000000
     max 636.2500000000
     "out" 3.800000
    }
    IOPItemOpConvertorRange "381" {
     min 636.7500000000
     max 637.2500000000
     "out" 3.810000
    }
    IOPItemOpConvertorRange "382" {
     min 637.7500000000
     max 638.2500000000
     "out" 3.820000
    }
    IOPItemOpConvertorRange "383" {
     min 638.7500000000
     max 639.2500000000
     "out" 3.830000
    }
    IOPItemOpConvertorRange "384" {
     min 639.7500000000
     max 640.2500000000
     "out" 3.840000
    }
    IOPItemOpConvertorRange "385" {
     min 640.7500000000
     max 641.2500000000
     "out" 3.850000
    }
    IOPItemOpConvertorRange "386" {
     min 641.7500000000
     max 642.2500000000
     "out" 3.860000
    }
    IOPItemOpConvertorRange "387" {
     min 642.7500000000
     max 643.2500000000
     "out" 3.870000
    }
    IOPItemOpConvertorRange "388" {
     min 643.7500000000
     max 644.2500000000
     "out" 3.880000
    }
    IOPItemOpConvertorRange "389" {
     min 644.7500000000
     max 645.2500000000
     "out" 3.890000
    }
    IOPItemOpConvertorRange "390" {
     min 645.7500000000
     max 646.2500000000
     "out" 3.900000
    }
    IOPItemOpConvertorRange "391" {
     min 646.7500000000
     max 647.2500000000
     "out" 3.910000
    }
    IOPItemOpConvertorRange "392" {
     min 647.7500000000
     max 648.2500000000
     "out" 3.920000
    }
    IOPItemOpConvertorRange "393" {
     min 648.7500000000
     max 649.2500000000
     "out" 3.930000
    }
    IOPItemOpConvertorRange "394" {
     min 649.7500000000
     max 650.2500000000
     "out" 3.940000
    }
    IOPItemOpConvertorRange "395" {
     min 650.7500000000
     max 651.2500000000
     "out" 3.950000
    }
    IOPItemOpConvertorRange "396" {
     min 651.7500000000
     max 652.2500000000
     "out" 3.960000
    }
    IOPItemOpConvertorRange "397" {
     min 652.7500000000
     max 653.2500000000
     "out" 3.970000
    }
    IOPItemOpConvertorRange "398" {
     min 653.7500000000
     max 654.2500000000
     "out" 3.980000
    }
    IOPItemOpConvertorRange "399" {
     min 654.7500000000
     max 655.2500000000
     "out" 3.990000
    }
    IOPItemOpConvertorRange "400" {
     min 655.7500000000
     max 656.2500000000
     "out" 4.000000
    }
    IOPItemOpConvertorRange "401" {
     min 656.7500000000
     max 657.2500000000
     "out" 4.010000
    }
    IOPItemOpConvertorRange "402" {
     min 657.7500000000
     max 658.2500000000
     "out" 4.020000
    }
    IOPItemOpConvertorRange "403" {
     min 658.7500000000
     max 659.2500000000
     "out" 4.030000
    }
    IOPItemOpConvertorRange "404" {
     min 659.7500000000
     max 660.2500000000
     "out" 4.040000
    }
    IOPItemOpConvertorRange "405" {
     min 660.7500000000
     max 661.2500000000
     "out" 4.050000
    }
    IOPItemOpConvertorRange "406" {
     min 661.7500000000
     max 662.2500000000
     "out" 4.060000
    }
    IOPItemOpConvertorRange "407" {
     min 662.7500000000
     max 663.2500000000
     "out" 4.070000
    }
    IOPItemOpConvertorRange "408" {
     min 663.7500000000
     max 664.2500000000
     "out" 4.080000
    }
    IOPItemOpConvertorRange "409" {
     min 664.7500000000
     max 665.2500000000
     "out" 4.090000
    }
    IOPItemOpConvertorRange "410" {
     min 665.7500000000
     max 666.2500000000
     "out" 4.100000
    }
    IOPItemOpConvertorRange "411" {
     min 666.7500000000
     max 667.2500000000
     "out" 4.110000
    }
    IOPItemOpConvertorRange "412" {
     min 667.7500000000
     max 668.2500000000
     "out" 4.120000
    }
    IOPItemOpConvertorRange "413" {
     min 668.7500000000
     max 669.2500000000
     "out" 4.130000
    }
    IOPItemOpConvertorRange "414" {
     min 669.7500000000
     max 670.2500000000
     "out" 4.140000
    }
    IOPItemOpConvertorRange "415" {
     min 670.7500000000
     max 671.2500000000
     "out" 4.150000
    }
    IOPItemOpConvertorRange "416" {
     min 671.7500000000
     max 672.2500000000
     "out" 4.160000
    }
    IOPItemOpConvertorRange "417" {
     min 672.7500000000
     max 673.2500000000
     "out" 4.170000
    }
    IOPItemOpConvertorRange "418" {
     min 673.7500000000
     max 674.2500000000
     "out" 4.180000
    }
    IOPItemOpConvertorRange "419" {
     min 674.7500000000
     max 675.2500000000
     "out" 4.190000
    }
    IOPItemOpConvertorRange "420" {
     min 675.7500000000
     max 676.2500000000
     "out" 4.200000
    }
    IOPItemOpConvertorRange "421" {
     min 676.7500000000
     max 677.2500000000
     "out" 4.210000
    }
    IOPItemOpConvertorRange "422" {
     min 677.7500000000
     max 678.2500000000
     "out" 4.220000
    }
    IOPItemOpConvertorRange "423" {
     min 678.7500000000
     max 679.2500000000
     "out" 4.230000
    }
    IOPItemOpConvertorRange "424" {
     min 679.7500000000
     max 680.2500000000
     "out" 4.240000
    }
    IOPItemOpConvertorRange "425" {
     min 680.7500000000
     max 681.2500000000
     "out" 4.250000
    }
    IOPItemOpConvertorRange "426" {
     min 681.7500000000
     max 682.2500000000
     "out" 4.260000
    }
    IOPItemOpConvertorRange "427" {
     min 682.7500000000
     max 683.2500000000
     "out" 4.270000
    }
    IOPItemOpConvertorRange "428" {
     min 683.7500000000
     max 684.2500000000
     "out" 4.280000
    }
    IOPItemOpConvertorRange "429" {
     min 684.7500000000
     max 685.2500000000
     "out" 4.290000
    }
    IOPItemOpConvertorRange "430" {
     min 685.7500000000
     max 686.2500000000
     "out" 4.300000
    }
    IOPItemOpConvertorRange "431" {
     min 686.7500000000
     max 687.2500000000
     "out" 4.310000
    }
    IOPItemOpConvertorRange "432" {
     min 687.7500000000
     max 688.2500000000
     "out" 4.320000
    }
    IOPItemOpConvertorRange "433" {
     min 688.7500000000
     max 689.2500000000
     "out" 4.330000
    }
    IOPItemOpConvertorRange "434" {
     min 689.7500000000
     max 690.2500000000
     "out" 4.340000
    }
    IOPItemOpConvertorRange "435" {
     min 690.7500000000
     max 691.2500000000
     "out" 4.350000
    }
    IOPItemOpConvertorRange "436" {
     min 691.7500000000
     max 692.2500000000
     "out" 4.360000
    }
    IOPItemOpConvertorRange "437" {
     min 692.7500000000
     max 693.2500000000
     "out" 4.370000
    }
    IOPItemOpConvertorRange "438" {
     min 693.7500000000
     max 694.2500000000
     "out" 4.380000
    }
    IOPItemOpConvertorRange "439" {
     min 694.7500000000
     max 695.2500000000
     "out" 4.390000
    }
    IOPItemOpConvertorRange "440" {
     min 695.7500000000
     max 696.2500000000
     "out" 4.400000
    }
    IOPItemOpConvertorRange "441" {
     min 696.7500000000
     max 697.2500000000
     "out" 4.410000
    }
    IOPItemOpConvertorRange "442" {
     min 697.7500000000
     max 698.2500000000
     "out" 4.420000
    }
    IOPItemOpConvertorRange "443" {
     min 698.7500000000
     max 699.2500000000
     "out" 4.430000
    }
    IOPItemOpConvertorRange "444" {
     min 699.7500000000
     max 700.2500000000
     "out" 4.440000
    }
    IOPItemOpConvertorRange "445" {
     min 700.7500000000
     max 701.2500000000
     "out" 4.450000
    }
    IOPItemOpConvertorRange "446" {
     min 701.7500000000
     max 702.2500000000
     "out" 4.460000
    }
    IOPItemOpConvertorRange "447" {
     min 702.7500000000
     max 703.2500000000
     "out" 4.470000
    }
    IOPItemOpConvertorRange "448" {
     min 703.7500000000
     max 704.2500000000
     "out" 4.480000
    }
    IOPItemOpConvertorRange "449" {
     min 704.7500000000
     max 705.2500000000
     "out" 4.490000
    }
    IOPItemOpConvertorRange "450" {
     min 705.7500000000
     max 706.2500000000
     "out" 4.500000
    }
    IOPItemOpConvertorRange "451" {
     min 706.7500000000
     max 707.2500000000
     "out" 4.510000
    }
    IOPItemOpConvertorRange "452" {
     min 707.7500000000
     max 708.2500000000
     "out" 4.520000
    }
    IOPItemOpConvertorRange "453" {
     min 708.7500000000
     max 709.2500000000
     "out" 4.530000
    }
    IOPItemOpConvertorRange "454" {
     min 709.7500000000
     max 710.2500000000
     "out" 4.540000
    }
    IOPItemOpConvertorRange "455" {
     min 710.7500000000
     max 711.2500000000
     "out" 4.550000
    }
    IOPItemOpConvertorRange "456" {
     min 711.7500000000
     max 712.2500000000
     "out" 4.560000
    }
    IOPItemOpConvertorRange "457" {
     min 712.7500000000
     max 713.2500000000
     "out" 4.570000
    }
    IOPItemOpConvertorRange "458" {
     min 713.7500000000
     max 714.2500000000
     "out" 4.580000
    }
    IOPItemOpConvertorRange "459" {
     min 714.7500000000
     max 715.2500000000
     "out" 4.590000
    }
    IOPItemOpConvertorRange "460" {
     min 715.7500000000
     max 716.2500000000
     "out" 4.600000
    }
    IOPItemOpConvertorRange "461" {
     min 716.7500000000
     max 717.2500000000
     "out" 4.610000
    }
    IOPItemOpConvertorRange "462" {
     min 717.7500000000
     max 718.2500000000
     "out" 4.620000
    }
    IOPItemOpConvertorRange "463" {
     min 718.7500000000
     max 719.2500000000
     "out" 4.630000
    }
    IOPItemOpConvertorRange "464" {
     min 719.7500000000
     max 720.2500000000
     "out" 4.640000
    }
    IOPItemOpConvertorRange "465" {
     min 720.7500000000
     max 721.2500000000
     "out" 4.650000
    }
    IOPItemOpConvertorRange "466" {
     min 721.7500000000
     max 722.2500000000
     "out" 4.660000
    }
    IOPItemOpConvertorRange "467" {
     min 722.7500000000
     max 723.2500000000
     "out" 4.670000
    }
    IOPItemOpConvertorRange "468" {
     min 723.7500000000
     max 724.2500000000
     "out" 4.680000
    }
    IOPItemOpConvertorRange "469" {
     min 724.7500000000
     max 725.2500000000
     "out" 4.690000
    }
    IOPItemOpConvertorRange "470" {
     min 725.7500000000
     max 726.2500000000
     "out" 4.700000
    }
    IOPItemOpConvertorRange "471" {
     min 726.7500000000
     max 727.2500000000
     "out" 4.710000
    }
    IOPItemOpConvertorRange "472" {
     min 727.7500000000
     max 728.2500000000
     "out" 4.720000
    }
    IOPItemOpConvertorRange "473" {
     min 728.7500000000
     max 729.2500000000
     "out" 4.730000
    }
    IOPItemOpConvertorRange "474" {
     min 729.7500000000
     max 730.2500000000
     "out" 4.740000
    }
    IOPItemOpConvertorRange "475" {
     min 730.7500000000
     max 731.2500000000
     "out" 4.750000
    }
    IOPItemOpConvertorRange "476" {
     min 731.7500000000
     max 732.2500000000
     "out" 4.760000
    }
    IOPItemOpConvertorRange "477" {
     min 732.7500000000
     max 733.2500000000
     "out" 4.770000
    }
    IOPItemOpConvertorRange "478" {
     min 733.7500000000
     max 734.2500000000
     "out" 4.780000
    }
    IOPItemOpConvertorRange "479" {
     min 734.7500000000
     max 735.2500000000
     "out" 4.790000
    }
    IOPItemOpConvertorRange "480" {
     min 735.7500000000
     max 736.2500000000
     "out" 4.800000
    }
    IOPItemOpConvertorRange "481" {
     min 736.7500000000
     max 737.2500000000
     "out" 4.810000
    }
    IOPItemOpConvertorRange "482" {
     min 737.7500000000
     max 738.2500000000
     "out" 4.820000
    }
    IOPItemOpConvertorRange "483" {
     min 738.7500000000
     max 739.2500000000
     "out" 4.830000
    }
    IOPItemOpConvertorRange "484" {
     min 739.7500000000
     max 740.2500000000
     "out" 4.840000
    }
    IOPItemOpConvertorRange "485" {
     min 740.7500000000
     max 741.2500000000
     "out" 4.850000
    }
    IOPItemOpConvertorRange "486" {
     min 741.7500000000
     max 742.2500000000
     "out" 4.860000
    }
    IOPItemOpConvertorRange "487" {
     min 742.7500000000
     max 743.2500000000
     "out" 4.870000
    }
    IOPItemOpConvertorRange "488" {
     min 743.7500000000
     max 744.2500000000
     "out" 4.880000
    }
    IOPItemOpConvertorRange "489" {
     min 744.7500000000
     max 745.2500000000
     "out" 4.890000
    }
    IOPItemOpConvertorRange "490" {
     min 745.7500000000
     max 746.2500000000
     "out" 4.900000
    }
    IOPItemOpConvertorRange "491" {
     min 746.7500000000
     max 747.2500000000
     "out" 4.910000
    }
    IOPItemOpConvertorRange "492" {
     min 747.7500000000
     max 748.2500000000
     "out" 4.920000
    }
    IOPItemOpConvertorRange "493" {
     min 748.7500000000
     max 749.2500000000
     "out" 4.930000
    }
    IOPItemOpConvertorRange "494" {
     min 749.7500000000
     max 750.2500000000
     "out" 4.940000
    }
    IOPItemOpConvertorRange "495" {
     min 750.7500000000
     max 751.2500000000
     "out" 4.950000
    }
    IOPItemOpConvertorRange "496" {
     min 751.7500000000
     max 752.2500000000
     "out" 4.960000
    }
    IOPItemOpConvertorRange "497" {
     min 752.7500000000
     max 753.2500000000
     "out" 4.970000
    }
    IOPItemOpConvertorRange "498" {
     min 753.7500000000
     max 754.2500000000
     "out" 4.980000
    }
    IOPItemOpConvertorRange "499" {
     min 754.7500000000
     max 755.2500000000
     "out" 4.990000
    }
    IOPItemOpConvertorRange "500" {
     min 755.7500000000
     max 756.2500000000
     "out" 5.000000
    }
   }
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 4
   name "Player gain"
   tl 576 -736
   input 7
  }
  IOPItemOutputClass {
   id 11
   name "Muffled"
   tl 576 -496
   input 9
  }
  IOPItemOutputClass {
   id 20
   name "Through panel"
   tl 576 -272
   input 15
  }
 }
}

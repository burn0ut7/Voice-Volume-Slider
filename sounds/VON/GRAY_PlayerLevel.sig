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
   value 8388608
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
   name "Listener setting"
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
   name "Player level"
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
     "out" 0.000100
    }
    IOPItemOpConvertorRange "2" {
     min 257.7500000000
     max 258.2500000000
     "out" 0.000400
    }
    IOPItemOpConvertorRange "3" {
     min 258.7500000000
     max 259.2500000000
     "out" 0.000900
    }
    IOPItemOpConvertorRange "4" {
     min 259.7500000000
     max 260.2500000000
     "out" 0.001600
    }
    IOPItemOpConvertorRange "5" {
     min 260.7500000000
     max 261.2500000000
     "out" 0.002500
    }
    IOPItemOpConvertorRange "6" {
     min 261.7500000000
     max 262.2500000000
     "out" 0.003600
    }
    IOPItemOpConvertorRange "7" {
     min 262.7500000000
     max 263.2500000000
     "out" 0.004900
    }
    IOPItemOpConvertorRange "8" {
     min 263.7500000000
     max 264.2500000000
     "out" 0.006400
    }
    IOPItemOpConvertorRange "9" {
     min 264.7500000000
     max 265.2500000000
     "out" 0.008100
    }
    IOPItemOpConvertorRange "10" {
     min 265.7500000000
     max 266.2500000000
     "out" 0.010000
    }
    IOPItemOpConvertorRange "11" {
     min 266.7500000000
     max 267.2500000000
     "out" 0.012100
    }
    IOPItemOpConvertorRange "12" {
     min 267.7500000000
     max 268.2500000000
     "out" 0.014400
    }
    IOPItemOpConvertorRange "13" {
     min 268.7500000000
     max 269.2500000000
     "out" 0.016900
    }
    IOPItemOpConvertorRange "14" {
     min 269.7500000000
     max 270.2500000000
     "out" 0.019600
    }
    IOPItemOpConvertorRange "15" {
     min 270.7500000000
     max 271.2500000000
     "out" 0.022500
    }
    IOPItemOpConvertorRange "16" {
     min 271.7500000000
     max 272.2500000000
     "out" 0.025600
    }
    IOPItemOpConvertorRange "17" {
     min 272.7500000000
     max 273.2500000000
     "out" 0.028900
    }
    IOPItemOpConvertorRange "18" {
     min 273.7500000000
     max 274.2500000000
     "out" 0.032400
    }
    IOPItemOpConvertorRange "19" {
     min 274.7500000000
     max 275.2500000000
     "out" 0.036100
    }
    IOPItemOpConvertorRange "20" {
     min 275.7500000000
     max 276.2500000000
     "out" 0.040000
    }
    IOPItemOpConvertorRange "21" {
     min 276.7500000000
     max 277.2500000000
     "out" 0.044100
    }
    IOPItemOpConvertorRange "22" {
     min 277.7500000000
     max 278.2500000000
     "out" 0.048400
    }
    IOPItemOpConvertorRange "23" {
     min 278.7500000000
     max 279.2500000000
     "out" 0.052900
    }
    IOPItemOpConvertorRange "24" {
     min 279.7500000000
     max 280.2500000000
     "out" 0.057600
    }
    IOPItemOpConvertorRange "25" {
     min 280.7500000000
     max 281.2500000000
     "out" 0.062500
    }
    IOPItemOpConvertorRange "26" {
     min 281.7500000000
     max 282.2500000000
     "out" 0.067600
    }
    IOPItemOpConvertorRange "27" {
     min 282.7500000000
     max 283.2500000000
     "out" 0.072900
    }
    IOPItemOpConvertorRange "28" {
     min 283.7500000000
     max 284.2500000000
     "out" 0.078400
    }
    IOPItemOpConvertorRange "29" {
     min 284.7500000000
     max 285.2500000000
     "out" 0.084100
    }
    IOPItemOpConvertorRange "30" {
     min 285.7500000000
     max 286.2500000000
     "out" 0.090000
    }
    IOPItemOpConvertorRange "31" {
     min 286.7500000000
     max 287.2500000000
     "out" 0.096100
    }
    IOPItemOpConvertorRange "32" {
     min 287.7500000000
     max 288.2500000000
     "out" 0.102400
    }
    IOPItemOpConvertorRange "33" {
     min 288.7500000000
     max 289.2500000000
     "out" 0.108900
    }
    IOPItemOpConvertorRange "34" {
     min 289.7500000000
     max 290.2500000000
     "out" 0.115600
    }
    IOPItemOpConvertorRange "35" {
     min 290.7500000000
     max 291.2500000000
     "out" 0.122500
    }
    IOPItemOpConvertorRange "36" {
     min 291.7500000000
     max 292.2500000000
     "out" 0.129600
    }
    IOPItemOpConvertorRange "37" {
     min 292.7500000000
     max 293.2500000000
     "out" 0.136900
    }
    IOPItemOpConvertorRange "38" {
     min 293.7500000000
     max 294.2500000000
     "out" 0.144400
    }
    IOPItemOpConvertorRange "39" {
     min 294.7500000000
     max 295.2500000000
     "out" 0.152100
    }
    IOPItemOpConvertorRange "40" {
     min 295.7500000000
     max 296.2500000000
     "out" 0.160000
    }
    IOPItemOpConvertorRange "41" {
     min 296.7500000000
     max 297.2500000000
     "out" 0.168100
    }
    IOPItemOpConvertorRange "42" {
     min 297.7500000000
     max 298.2500000000
     "out" 0.176400
    }
    IOPItemOpConvertorRange "43" {
     min 298.7500000000
     max 299.2500000000
     "out" 0.184900
    }
    IOPItemOpConvertorRange "44" {
     min 299.7500000000
     max 300.2500000000
     "out" 0.193600
    }
    IOPItemOpConvertorRange "45" {
     min 300.7500000000
     max 301.2500000000
     "out" 0.202500
    }
    IOPItemOpConvertorRange "46" {
     min 301.7500000000
     max 302.2500000000
     "out" 0.211600
    }
    IOPItemOpConvertorRange "47" {
     min 302.7500000000
     max 303.2500000000
     "out" 0.220900
    }
    IOPItemOpConvertorRange "48" {
     min 303.7500000000
     max 304.2500000000
     "out" 0.230400
    }
    IOPItemOpConvertorRange "49" {
     min 304.7500000000
     max 305.2500000000
     "out" 0.240100
    }
    IOPItemOpConvertorRange "50" {
     min 305.7500000000
     max 306.2500000000
     "out" 0.250000
    }
    IOPItemOpConvertorRange "51" {
     min 306.7500000000
     max 307.2500000000
     "out" 0.260100
    }
    IOPItemOpConvertorRange "52" {
     min 307.7500000000
     max 308.2500000000
     "out" 0.270400
    }
    IOPItemOpConvertorRange "53" {
     min 308.7500000000
     max 309.2500000000
     "out" 0.280900
    }
    IOPItemOpConvertorRange "54" {
     min 309.7500000000
     max 310.2500000000
     "out" 0.291600
    }
    IOPItemOpConvertorRange "55" {
     min 310.7500000000
     max 311.2500000000
     "out" 0.302500
    }
    IOPItemOpConvertorRange "56" {
     min 311.7500000000
     max 312.2500000000
     "out" 0.313600
    }
    IOPItemOpConvertorRange "57" {
     min 312.7500000000
     max 313.2500000000
     "out" 0.324900
    }
    IOPItemOpConvertorRange "58" {
     min 313.7500000000
     max 314.2500000000
     "out" 0.336400
    }
    IOPItemOpConvertorRange "59" {
     min 314.7500000000
     max 315.2500000000
     "out" 0.348100
    }
    IOPItemOpConvertorRange "60" {
     min 315.7500000000
     max 316.2500000000
     "out" 0.360000
    }
    IOPItemOpConvertorRange "61" {
     min 316.7500000000
     max 317.2500000000
     "out" 0.372100
    }
    IOPItemOpConvertorRange "62" {
     min 317.7500000000
     max 318.2500000000
     "out" 0.384400
    }
    IOPItemOpConvertorRange "63" {
     min 318.7500000000
     max 319.2500000000
     "out" 0.396900
    }
    IOPItemOpConvertorRange "64" {
     min 319.7500000000
     max 320.2500000000
     "out" 0.409600
    }
    IOPItemOpConvertorRange "65" {
     min 320.7500000000
     max 321.2500000000
     "out" 0.422500
    }
    IOPItemOpConvertorRange "66" {
     min 321.7500000000
     max 322.2500000000
     "out" 0.435600
    }
    IOPItemOpConvertorRange "67" {
     min 322.7500000000
     max 323.2500000000
     "out" 0.448900
    }
    IOPItemOpConvertorRange "68" {
     min 323.7500000000
     max 324.2500000000
     "out" 0.462400
    }
    IOPItemOpConvertorRange "69" {
     min 324.7500000000
     max 325.2500000000
     "out" 0.476100
    }
    IOPItemOpConvertorRange "70" {
     min 325.7500000000
     max 326.2500000000
     "out" 0.490000
    }
    IOPItemOpConvertorRange "71" {
     min 326.7500000000
     max 327.2500000000
     "out" 0.504100
    }
    IOPItemOpConvertorRange "72" {
     min 327.7500000000
     max 328.2500000000
     "out" 0.518400
    }
    IOPItemOpConvertorRange "73" {
     min 328.7500000000
     max 329.2500000000
     "out" 0.532900
    }
    IOPItemOpConvertorRange "74" {
     min 329.7500000000
     max 330.2500000000
     "out" 0.547600
    }
    IOPItemOpConvertorRange "75" {
     min 330.7500000000
     max 331.2500000000
     "out" 0.562500
    }
    IOPItemOpConvertorRange "76" {
     min 331.7500000000
     max 332.2500000000
     "out" 0.577600
    }
    IOPItemOpConvertorRange "77" {
     min 332.7500000000
     max 333.2500000000
     "out" 0.592900
    }
    IOPItemOpConvertorRange "78" {
     min 333.7500000000
     max 334.2500000000
     "out" 0.608400
    }
    IOPItemOpConvertorRange "79" {
     min 334.7500000000
     max 335.2500000000
     "out" 0.624100
    }
    IOPItemOpConvertorRange "80" {
     min 335.7500000000
     max 336.2500000000
     "out" 0.640000
    }
    IOPItemOpConvertorRange "81" {
     min 336.7500000000
     max 337.2500000000
     "out" 0.656100
    }
    IOPItemOpConvertorRange "82" {
     min 337.7500000000
     max 338.2500000000
     "out" 0.672400
    }
    IOPItemOpConvertorRange "83" {
     min 338.7500000000
     max 339.2500000000
     "out" 0.688900
    }
    IOPItemOpConvertorRange "84" {
     min 339.7500000000
     max 340.2500000000
     "out" 0.705600
    }
    IOPItemOpConvertorRange "85" {
     min 340.7500000000
     max 341.2500000000
     "out" 0.722500
    }
    IOPItemOpConvertorRange "86" {
     min 341.7500000000
     max 342.2500000000
     "out" 0.739600
    }
    IOPItemOpConvertorRange "87" {
     min 342.7500000000
     max 343.2500000000
     "out" 0.756900
    }
    IOPItemOpConvertorRange "88" {
     min 343.7500000000
     max 344.2500000000
     "out" 0.774400
    }
    IOPItemOpConvertorRange "89" {
     min 344.7500000000
     max 345.2500000000
     "out" 0.792100
    }
    IOPItemOpConvertorRange "90" {
     min 345.7500000000
     max 346.2500000000
     "out" 0.810000
    }
    IOPItemOpConvertorRange "91" {
     min 346.7500000000
     max 347.2500000000
     "out" 0.828100
    }
    IOPItemOpConvertorRange "92" {
     min 347.7500000000
     max 348.2500000000
     "out" 0.846400
    }
    IOPItemOpConvertorRange "93" {
     min 348.7500000000
     max 349.2500000000
     "out" 0.864900
    }
    IOPItemOpConvertorRange "94" {
     min 349.7500000000
     max 350.2500000000
     "out" 0.883600
    }
    IOPItemOpConvertorRange "95" {
     min 350.7500000000
     max 351.2500000000
     "out" 0.902500
    }
    IOPItemOpConvertorRange "96" {
     min 351.7500000000
     max 352.2500000000
     "out" 0.921600
    }
    IOPItemOpConvertorRange "97" {
     min 352.7500000000
     max 353.2500000000
     "out" 0.940900
    }
    IOPItemOpConvertorRange "98" {
     min 353.7500000000
     max 354.2500000000
     "out" 0.960400
    }
    IOPItemOpConvertorRange "99" {
     min 354.7500000000
     max 355.2500000000
     "out" 0.980100
    }
    IOPItemOpConvertorRange "100" {
     min 355.7500000000
     max 356.2500000000
     "out" 1.000000
    }
    IOPItemOpConvertorRange "101" {
     min 356.7500000000
     max 357.2500000000
     "out" 1.020100
    }
    IOPItemOpConvertorRange "102" {
     min 357.7500000000
     max 358.2500000000
     "out" 1.040400
    }
    IOPItemOpConvertorRange "103" {
     min 358.7500000000
     max 359.2500000000
     "out" 1.060900
    }
    IOPItemOpConvertorRange "104" {
     min 359.7500000000
     max 360.2500000000
     "out" 1.081600
    }
    IOPItemOpConvertorRange "105" {
     min 360.7500000000
     max 361.2500000000
     "out" 1.102500
    }
    IOPItemOpConvertorRange "106" {
     min 361.7500000000
     max 362.2500000000
     "out" 1.123600
    }
    IOPItemOpConvertorRange "107" {
     min 362.7500000000
     max 363.2500000000
     "out" 1.144900
    }
    IOPItemOpConvertorRange "108" {
     min 363.7500000000
     max 364.2500000000
     "out" 1.166400
    }
    IOPItemOpConvertorRange "109" {
     min 364.7500000000
     max 365.2500000000
     "out" 1.188100
    }
    IOPItemOpConvertorRange "110" {
     min 365.7500000000
     max 366.2500000000
     "out" 1.210000
    }
    IOPItemOpConvertorRange "111" {
     min 366.7500000000
     max 367.2500000000
     "out" 1.232100
    }
    IOPItemOpConvertorRange "112" {
     min 367.7500000000
     max 368.2500000000
     "out" 1.254400
    }
    IOPItemOpConvertorRange "113" {
     min 368.7500000000
     max 369.2500000000
     "out" 1.276900
    }
    IOPItemOpConvertorRange "114" {
     min 369.7500000000
     max 370.2500000000
     "out" 1.299600
    }
    IOPItemOpConvertorRange "115" {
     min 370.7500000000
     max 371.2500000000
     "out" 1.322500
    }
    IOPItemOpConvertorRange "116" {
     min 371.7500000000
     max 372.2500000000
     "out" 1.345600
    }
    IOPItemOpConvertorRange "117" {
     min 372.7500000000
     max 373.2500000000
     "out" 1.368900
    }
    IOPItemOpConvertorRange "118" {
     min 373.7500000000
     max 374.2500000000
     "out" 1.392400
    }
    IOPItemOpConvertorRange "119" {
     min 374.7500000000
     max 375.2500000000
     "out" 1.416100
    }
    IOPItemOpConvertorRange "120" {
     min 375.7500000000
     max 376.2500000000
     "out" 1.440000
    }
    IOPItemOpConvertorRange "121" {
     min 376.7500000000
     max 377.2500000000
     "out" 1.464100
    }
    IOPItemOpConvertorRange "122" {
     min 377.7500000000
     max 378.2500000000
     "out" 1.488400
    }
    IOPItemOpConvertorRange "123" {
     min 378.7500000000
     max 379.2500000000
     "out" 1.512900
    }
    IOPItemOpConvertorRange "124" {
     min 379.7500000000
     max 380.2500000000
     "out" 1.537600
    }
    IOPItemOpConvertorRange "125" {
     min 380.7500000000
     max 381.2500000000
     "out" 1.562500
    }
    IOPItemOpConvertorRange "126" {
     min 381.7500000000
     max 382.2500000000
     "out" 1.587600
    }
    IOPItemOpConvertorRange "127" {
     min 382.7500000000
     max 383.2500000000
     "out" 1.612900
    }
    IOPItemOpConvertorRange "128" {
     min 383.7500000000
     max 384.2500000000
     "out" 1.638400
    }
    IOPItemOpConvertorRange "129" {
     min 384.7500000000
     max 385.2500000000
     "out" 1.664100
    }
    IOPItemOpConvertorRange "130" {
     min 385.7500000000
     max 386.2500000000
     "out" 1.690000
    }
    IOPItemOpConvertorRange "131" {
     min 386.7500000000
     max 387.2500000000
     "out" 1.716100
    }
    IOPItemOpConvertorRange "132" {
     min 387.7500000000
     max 388.2500000000
     "out" 1.742400
    }
    IOPItemOpConvertorRange "133" {
     min 388.7500000000
     max 389.2500000000
     "out" 1.768900
    }
    IOPItemOpConvertorRange "134" {
     min 389.7500000000
     max 390.2500000000
     "out" 1.795600
    }
    IOPItemOpConvertorRange "135" {
     min 390.7500000000
     max 391.2500000000
     "out" 1.822500
    }
    IOPItemOpConvertorRange "136" {
     min 391.7500000000
     max 392.2500000000
     "out" 1.849600
    }
    IOPItemOpConvertorRange "137" {
     min 392.7500000000
     max 393.2500000000
     "out" 1.876900
    }
    IOPItemOpConvertorRange "138" {
     min 393.7500000000
     max 394.2500000000
     "out" 1.904400
    }
    IOPItemOpConvertorRange "139" {
     min 394.7500000000
     max 395.2500000000
     "out" 1.932100
    }
    IOPItemOpConvertorRange "140" {
     min 395.7500000000
     max 396.2500000000
     "out" 1.960000
    }
    IOPItemOpConvertorRange "141" {
     min 396.7500000000
     max 397.2500000000
     "out" 1.988100
    }
    IOPItemOpConvertorRange "142" {
     min 397.7500000000
     max 398.2500000000
     "out" 2.016400
    }
    IOPItemOpConvertorRange "143" {
     min 398.7500000000
     max 399.2500000000
     "out" 2.044900
    }
    IOPItemOpConvertorRange "144" {
     min 399.7500000000
     max 400.2500000000
     "out" 2.073600
    }
    IOPItemOpConvertorRange "145" {
     min 400.7500000000
     max 401.2500000000
     "out" 2.102500
    }
    IOPItemOpConvertorRange "146" {
     min 401.7500000000
     max 402.2500000000
     "out" 2.131600
    }
    IOPItemOpConvertorRange "147" {
     min 402.7500000000
     max 403.2500000000
     "out" 2.160900
    }
    IOPItemOpConvertorRange "148" {
     min 403.7500000000
     max 404.2500000000
     "out" 2.190400
    }
    IOPItemOpConvertorRange "149" {
     min 404.7500000000
     max 405.2500000000
     "out" 2.220100
    }
    IOPItemOpConvertorRange "150" {
     min 405.7500000000
     max 406.2500000000
     "out" 2.250000
    }
    IOPItemOpConvertorRange "151" {
     min 406.7500000000
     max 407.2500000000
     "out" 2.280100
    }
    IOPItemOpConvertorRange "152" {
     min 407.7500000000
     max 408.2500000000
     "out" 2.310400
    }
    IOPItemOpConvertorRange "153" {
     min 408.7500000000
     max 409.2500000000
     "out" 2.340900
    }
    IOPItemOpConvertorRange "154" {
     min 409.7500000000
     max 410.2500000000
     "out" 2.371600
    }
    IOPItemOpConvertorRange "155" {
     min 410.7500000000
     max 411.2500000000
     "out" 2.402500
    }
    IOPItemOpConvertorRange "156" {
     min 411.7500000000
     max 412.2500000000
     "out" 2.433600
    }
    IOPItemOpConvertorRange "157" {
     min 412.7500000000
     max 413.2500000000
     "out" 2.464900
    }
    IOPItemOpConvertorRange "158" {
     min 413.7500000000
     max 414.2500000000
     "out" 2.496400
    }
    IOPItemOpConvertorRange "159" {
     min 414.7500000000
     max 415.2500000000
     "out" 2.528100
    }
    IOPItemOpConvertorRange "160" {
     min 415.7500000000
     max 416.2500000000
     "out" 2.560000
    }
    IOPItemOpConvertorRange "161" {
     min 416.7500000000
     max 417.2500000000
     "out" 2.592100
    }
    IOPItemOpConvertorRange "162" {
     min 417.7500000000
     max 418.2500000000
     "out" 2.624400
    }
    IOPItemOpConvertorRange "163" {
     min 418.7500000000
     max 419.2500000000
     "out" 2.656900
    }
    IOPItemOpConvertorRange "164" {
     min 419.7500000000
     max 420.2500000000
     "out" 2.689600
    }
    IOPItemOpConvertorRange "165" {
     min 420.7500000000
     max 421.2500000000
     "out" 2.722500
    }
    IOPItemOpConvertorRange "166" {
     min 421.7500000000
     max 422.2500000000
     "out" 2.755600
    }
    IOPItemOpConvertorRange "167" {
     min 422.7500000000
     max 423.2500000000
     "out" 2.788900
    }
    IOPItemOpConvertorRange "168" {
     min 423.7500000000
     max 424.2500000000
     "out" 2.822400
    }
    IOPItemOpConvertorRange "169" {
     min 424.7500000000
     max 425.2500000000
     "out" 2.856100
    }
    IOPItemOpConvertorRange "170" {
     min 425.7500000000
     max 426.2500000000
     "out" 2.890000
    }
    IOPItemOpConvertorRange "171" {
     min 426.7500000000
     max 427.2500000000
     "out" 2.924100
    }
    IOPItemOpConvertorRange "172" {
     min 427.7500000000
     max 428.2500000000
     "out" 2.958400
    }
    IOPItemOpConvertorRange "173" {
     min 428.7500000000
     max 429.2500000000
     "out" 2.992900
    }
    IOPItemOpConvertorRange "174" {
     min 429.7500000000
     max 430.2500000000
     "out" 3.027600
    }
    IOPItemOpConvertorRange "175" {
     min 430.7500000000
     max 431.2500000000
     "out" 3.062500
    }
    IOPItemOpConvertorRange "176" {
     min 431.7500000000
     max 432.2500000000
     "out" 3.097600
    }
    IOPItemOpConvertorRange "177" {
     min 432.7500000000
     max 433.2500000000
     "out" 3.132900
    }
    IOPItemOpConvertorRange "178" {
     min 433.7500000000
     max 434.2500000000
     "out" 3.168400
    }
    IOPItemOpConvertorRange "179" {
     min 434.7500000000
     max 435.2500000000
     "out" 3.204100
    }
    IOPItemOpConvertorRange "180" {
     min 435.7500000000
     max 436.2500000000
     "out" 3.240000
    }
    IOPItemOpConvertorRange "181" {
     min 436.7500000000
     max 437.2500000000
     "out" 3.276100
    }
    IOPItemOpConvertorRange "182" {
     min 437.7500000000
     max 438.2500000000
     "out" 3.312400
    }
    IOPItemOpConvertorRange "183" {
     min 438.7500000000
     max 439.2500000000
     "out" 3.348900
    }
    IOPItemOpConvertorRange "184" {
     min 439.7500000000
     max 440.2500000000
     "out" 3.385600
    }
    IOPItemOpConvertorRange "185" {
     min 440.7500000000
     max 441.2500000000
     "out" 3.422500
    }
    IOPItemOpConvertorRange "186" {
     min 441.7500000000
     max 442.2500000000
     "out" 3.459600
    }
    IOPItemOpConvertorRange "187" {
     min 442.7500000000
     max 443.2500000000
     "out" 3.496900
    }
    IOPItemOpConvertorRange "188" {
     min 443.7500000000
     max 444.2500000000
     "out" 3.534400
    }
    IOPItemOpConvertorRange "189" {
     min 444.7500000000
     max 445.2500000000
     "out" 3.572100
    }
    IOPItemOpConvertorRange "190" {
     min 445.7500000000
     max 446.2500000000
     "out" 3.610000
    }
    IOPItemOpConvertorRange "191" {
     min 446.7500000000
     max 447.2500000000
     "out" 3.648100
    }
    IOPItemOpConvertorRange "192" {
     min 447.7500000000
     max 448.2500000000
     "out" 3.686400
    }
    IOPItemOpConvertorRange "193" {
     min 448.7500000000
     max 449.2500000000
     "out" 3.724900
    }
    IOPItemOpConvertorRange "194" {
     min 449.7500000000
     max 450.2500000000
     "out" 3.763600
    }
    IOPItemOpConvertorRange "195" {
     min 450.7500000000
     max 451.2500000000
     "out" 3.802500
    }
    IOPItemOpConvertorRange "196" {
     min 451.7500000000
     max 452.2500000000
     "out" 3.841600
    }
    IOPItemOpConvertorRange "197" {
     min 452.7500000000
     max 453.2500000000
     "out" 3.880900
    }
    IOPItemOpConvertorRange "198" {
     min 453.7500000000
     max 454.2500000000
     "out" 3.920400
    }
    IOPItemOpConvertorRange "199" {
     min 454.7500000000
     max 455.2500000000
     "out" 3.960100
    }
    IOPItemOpConvertorRange "200" {
     min 455.7500000000
     max 456.2500000000
     "out" 4.000000
    }
    IOPItemOpConvertorRange "201" {
     min 456.7500000000
     max 457.2500000000
     "out" 4.040100
    }
    IOPItemOpConvertorRange "202" {
     min 457.7500000000
     max 458.2500000000
     "out" 4.080400
    }
    IOPItemOpConvertorRange "203" {
     min 458.7500000000
     max 459.2500000000
     "out" 4.120900
    }
    IOPItemOpConvertorRange "204" {
     min 459.7500000000
     max 460.2500000000
     "out" 4.161600
    }
    IOPItemOpConvertorRange "205" {
     min 460.7500000000
     max 461.2500000000
     "out" 4.202500
    }
    IOPItemOpConvertorRange "206" {
     min 461.7500000000
     max 462.2500000000
     "out" 4.243600
    }
    IOPItemOpConvertorRange "207" {
     min 462.7500000000
     max 463.2500000000
     "out" 4.284900
    }
    IOPItemOpConvertorRange "208" {
     min 463.7500000000
     max 464.2500000000
     "out" 4.326400
    }
    IOPItemOpConvertorRange "209" {
     min 464.7500000000
     max 465.2500000000
     "out" 4.368100
    }
    IOPItemOpConvertorRange "210" {
     min 465.7500000000
     max 466.2500000000
     "out" 4.410000
    }
    IOPItemOpConvertorRange "211" {
     min 466.7500000000
     max 467.2500000000
     "out" 4.452100
    }
    IOPItemOpConvertorRange "212" {
     min 467.7500000000
     max 468.2500000000
     "out" 4.494400
    }
    IOPItemOpConvertorRange "213" {
     min 468.7500000000
     max 469.2500000000
     "out" 4.536900
    }
    IOPItemOpConvertorRange "214" {
     min 469.7500000000
     max 470.2500000000
     "out" 4.579600
    }
    IOPItemOpConvertorRange "215" {
     min 470.7500000000
     max 471.2500000000
     "out" 4.622500
    }
    IOPItemOpConvertorRange "216" {
     min 471.7500000000
     max 472.2500000000
     "out" 4.665600
    }
    IOPItemOpConvertorRange "217" {
     min 472.7500000000
     max 473.2500000000
     "out" 4.708900
    }
    IOPItemOpConvertorRange "218" {
     min 473.7500000000
     max 474.2500000000
     "out" 4.752400
    }
    IOPItemOpConvertorRange "219" {
     min 474.7500000000
     max 475.2500000000
     "out" 4.796100
    }
    IOPItemOpConvertorRange "220" {
     min 475.7500000000
     max 476.2500000000
     "out" 4.840000
    }
    IOPItemOpConvertorRange "221" {
     min 476.7500000000
     max 477.2500000000
     "out" 4.884100
    }
    IOPItemOpConvertorRange "222" {
     min 477.7500000000
     max 478.2500000000
     "out" 4.928400
    }
    IOPItemOpConvertorRange "223" {
     min 478.7500000000
     max 479.2500000000
     "out" 4.972900
    }
    IOPItemOpConvertorRange "224" {
     min 479.7500000000
     max 480.2500000000
     "out" 5.017600
    }
    IOPItemOpConvertorRange "225" {
     min 480.7500000000
     max 481.2500000000
     "out" 5.062500
    }
    IOPItemOpConvertorRange "226" {
     min 481.7500000000
     max 482.2500000000
     "out" 5.107600
    }
    IOPItemOpConvertorRange "227" {
     min 482.7500000000
     max 483.2500000000
     "out" 5.152900
    }
    IOPItemOpConvertorRange "228" {
     min 483.7500000000
     max 484.2500000000
     "out" 5.198400
    }
    IOPItemOpConvertorRange "229" {
     min 484.7500000000
     max 485.2500000000
     "out" 5.244100
    }
    IOPItemOpConvertorRange "230" {
     min 485.7500000000
     max 486.2500000000
     "out" 5.290000
    }
    IOPItemOpConvertorRange "231" {
     min 486.7500000000
     max 487.2500000000
     "out" 5.336100
    }
    IOPItemOpConvertorRange "232" {
     min 487.7500000000
     max 488.2500000000
     "out" 5.382400
    }
    IOPItemOpConvertorRange "233" {
     min 488.7500000000
     max 489.2500000000
     "out" 5.428900
    }
    IOPItemOpConvertorRange "234" {
     min 489.7500000000
     max 490.2500000000
     "out" 5.475600
    }
    IOPItemOpConvertorRange "235" {
     min 490.7500000000
     max 491.2500000000
     "out" 5.522500
    }
    IOPItemOpConvertorRange "236" {
     min 491.7500000000
     max 492.2500000000
     "out" 5.569600
    }
    IOPItemOpConvertorRange "237" {
     min 492.7500000000
     max 493.2500000000
     "out" 5.616900
    }
    IOPItemOpConvertorRange "238" {
     min 493.7500000000
     max 494.2500000000
     "out" 5.664400
    }
    IOPItemOpConvertorRange "239" {
     min 494.7500000000
     max 495.2500000000
     "out" 5.712100
    }
    IOPItemOpConvertorRange "240" {
     min 495.7500000000
     max 496.2500000000
     "out" 5.760000
    }
    IOPItemOpConvertorRange "241" {
     min 496.7500000000
     max 497.2500000000
     "out" 5.808100
    }
    IOPItemOpConvertorRange "242" {
     min 497.7500000000
     max 498.2500000000
     "out" 5.856400
    }
    IOPItemOpConvertorRange "243" {
     min 498.7500000000
     max 499.2500000000
     "out" 5.904900
    }
    IOPItemOpConvertorRange "244" {
     min 499.7500000000
     max 500.2500000000
     "out" 5.953600
    }
    IOPItemOpConvertorRange "245" {
     min 500.7500000000
     max 501.2500000000
     "out" 6.002500
    }
    IOPItemOpConvertorRange "246" {
     min 501.7500000000
     max 502.2500000000
     "out" 6.051600
    }
    IOPItemOpConvertorRange "247" {
     min 502.7500000000
     max 503.2500000000
     "out" 6.100900
    }
    IOPItemOpConvertorRange "248" {
     min 503.7500000000
     max 504.2500000000
     "out" 6.150400
    }
    IOPItemOpConvertorRange "249" {
     min 504.7500000000
     max 505.2500000000
     "out" 6.200100
    }
    IOPItemOpConvertorRange "250" {
     min 505.7500000000
     max 506.2500000000
     "out" 6.250000
    }
    IOPItemOpConvertorRange "251" {
     min 506.7500000000
     max 507.2500000000
     "out" 6.300100
    }
    IOPItemOpConvertorRange "252" {
     min 507.7500000000
     max 508.2500000000
     "out" 6.350400
    }
    IOPItemOpConvertorRange "253" {
     min 508.7500000000
     max 509.2500000000
     "out" 6.400900
    }
    IOPItemOpConvertorRange "254" {
     min 509.7500000000
     max 510.2500000000
     "out" 6.451600
    }
    IOPItemOpConvertorRange "255" {
     min 510.7500000000
     max 511.2500000000
     "out" 6.502500
    }
    IOPItemOpConvertorRange "256" {
     min 511.7500000000
     max 512.2500000000
     "out" 6.553600
    }
    IOPItemOpConvertorRange "257" {
     min 512.7500000000
     max 513.2500000000
     "out" 6.604900
    }
    IOPItemOpConvertorRange "258" {
     min 513.7500000000
     max 514.2500000000
     "out" 6.656400
    }
    IOPItemOpConvertorRange "259" {
     min 514.7500000000
     max 515.2500000000
     "out" 6.708100
    }
    IOPItemOpConvertorRange "260" {
     min 515.7500000000
     max 516.2500000000
     "out" 6.760000
    }
    IOPItemOpConvertorRange "261" {
     min 516.7500000000
     max 517.2500000000
     "out" 6.812100
    }
    IOPItemOpConvertorRange "262" {
     min 517.7500000000
     max 518.2500000000
     "out" 6.864400
    }
    IOPItemOpConvertorRange "263" {
     min 518.7500000000
     max 519.2500000000
     "out" 6.916900
    }
    IOPItemOpConvertorRange "264" {
     min 519.7500000000
     max 520.2500000000
     "out" 6.969600
    }
    IOPItemOpConvertorRange "265" {
     min 520.7500000000
     max 521.2500000000
     "out" 7.022500
    }
    IOPItemOpConvertorRange "266" {
     min 521.7500000000
     max 522.2500000000
     "out" 7.075600
    }
    IOPItemOpConvertorRange "267" {
     min 522.7500000000
     max 523.2500000000
     "out" 7.128900
    }
    IOPItemOpConvertorRange "268" {
     min 523.7500000000
     max 524.2500000000
     "out" 7.182400
    }
    IOPItemOpConvertorRange "269" {
     min 524.7500000000
     max 525.2500000000
     "out" 7.236100
    }
    IOPItemOpConvertorRange "270" {
     min 525.7500000000
     max 526.2500000000
     "out" 7.290000
    }
    IOPItemOpConvertorRange "271" {
     min 526.7500000000
     max 527.2500000000
     "out" 7.344100
    }
    IOPItemOpConvertorRange "272" {
     min 527.7500000000
     max 528.2500000000
     "out" 7.398400
    }
    IOPItemOpConvertorRange "273" {
     min 528.7500000000
     max 529.2500000000
     "out" 7.452900
    }
    IOPItemOpConvertorRange "274" {
     min 529.7500000000
     max 530.2500000000
     "out" 7.507600
    }
    IOPItemOpConvertorRange "275" {
     min 530.7500000000
     max 531.2500000000
     "out" 7.562500
    }
    IOPItemOpConvertorRange "276" {
     min 531.7500000000
     max 532.2500000000
     "out" 7.617600
    }
    IOPItemOpConvertorRange "277" {
     min 532.7500000000
     max 533.2500000000
     "out" 7.672900
    }
    IOPItemOpConvertorRange "278" {
     min 533.7500000000
     max 534.2500000000
     "out" 7.728400
    }
    IOPItemOpConvertorRange "279" {
     min 534.7500000000
     max 535.2500000000
     "out" 7.784100
    }
    IOPItemOpConvertorRange "280" {
     min 535.7500000000
     max 536.2500000000
     "out" 7.840000
    }
    IOPItemOpConvertorRange "281" {
     min 536.7500000000
     max 537.2500000000
     "out" 7.896100
    }
    IOPItemOpConvertorRange "282" {
     min 537.7500000000
     max 538.2500000000
     "out" 7.952400
    }
    IOPItemOpConvertorRange "283" {
     min 538.7500000000
     max 539.2500000000
     "out" 8.008900
    }
    IOPItemOpConvertorRange "284" {
     min 539.7500000000
     max 540.2500000000
     "out" 8.065600
    }
    IOPItemOpConvertorRange "285" {
     min 540.7500000000
     max 541.2500000000
     "out" 8.122500
    }
    IOPItemOpConvertorRange "286" {
     min 541.7500000000
     max 542.2500000000
     "out" 8.179600
    }
    IOPItemOpConvertorRange "287" {
     min 542.7500000000
     max 543.2500000000
     "out" 8.236900
    }
    IOPItemOpConvertorRange "288" {
     min 543.7500000000
     max 544.2500000000
     "out" 8.294400
    }
    IOPItemOpConvertorRange "289" {
     min 544.7500000000
     max 545.2500000000
     "out" 8.352100
    }
    IOPItemOpConvertorRange "290" {
     min 545.7500000000
     max 546.2500000000
     "out" 8.410000
    }
    IOPItemOpConvertorRange "291" {
     min 546.7500000000
     max 547.2500000000
     "out" 8.468100
    }
    IOPItemOpConvertorRange "292" {
     min 547.7500000000
     max 548.2500000000
     "out" 8.526400
    }
    IOPItemOpConvertorRange "293" {
     min 548.7500000000
     max 549.2500000000
     "out" 8.584900
    }
    IOPItemOpConvertorRange "294" {
     min 549.7500000000
     max 550.2500000000
     "out" 8.643600
    }
    IOPItemOpConvertorRange "295" {
     min 550.7500000000
     max 551.2500000000
     "out" 8.702500
    }
    IOPItemOpConvertorRange "296" {
     min 551.7500000000
     max 552.2500000000
     "out" 8.761600
    }
    IOPItemOpConvertorRange "297" {
     min 552.7500000000
     max 553.2500000000
     "out" 8.820900
    }
    IOPItemOpConvertorRange "298" {
     min 553.7500000000
     max 554.2500000000
     "out" 8.880400
    }
    IOPItemOpConvertorRange "299" {
     min 554.7500000000
     max 555.2500000000
     "out" 8.940100
    }
    IOPItemOpConvertorRange "300" {
     min 555.7500000000
     max 556.2500000000
     "out" 9.000000
    }
    IOPItemOpConvertorRange "301" {
     min 556.7500000000
     max 557.2500000000
     "out" 9.060100
    }
    IOPItemOpConvertorRange "302" {
     min 557.7500000000
     max 558.2500000000
     "out" 9.120400
    }
    IOPItemOpConvertorRange "303" {
     min 558.7500000000
     max 559.2500000000
     "out" 9.180900
    }
    IOPItemOpConvertorRange "304" {
     min 559.7500000000
     max 560.2500000000
     "out" 9.241600
    }
    IOPItemOpConvertorRange "305" {
     min 560.7500000000
     max 561.2500000000
     "out" 9.302500
    }
    IOPItemOpConvertorRange "306" {
     min 561.7500000000
     max 562.2500000000
     "out" 9.363600
    }
    IOPItemOpConvertorRange "307" {
     min 562.7500000000
     max 563.2500000000
     "out" 9.424900
    }
    IOPItemOpConvertorRange "308" {
     min 563.7500000000
     max 564.2500000000
     "out" 9.486400
    }
    IOPItemOpConvertorRange "309" {
     min 564.7500000000
     max 565.2500000000
     "out" 9.548100
    }
    IOPItemOpConvertorRange "310" {
     min 565.7500000000
     max 566.2500000000
     "out" 9.610000
    }
    IOPItemOpConvertorRange "311" {
     min 566.7500000000
     max 567.2500000000
     "out" 9.672100
    }
    IOPItemOpConvertorRange "312" {
     min 567.7500000000
     max 568.2500000000
     "out" 9.734400
    }
    IOPItemOpConvertorRange "313" {
     min 568.7500000000
     max 569.2500000000
     "out" 9.796900
    }
    IOPItemOpConvertorRange "314" {
     min 569.7500000000
     max 570.2500000000
     "out" 9.859600
    }
    IOPItemOpConvertorRange "315" {
     min 570.7500000000
     max 571.2500000000
     "out" 9.922500
    }
    IOPItemOpConvertorRange "316" {
     min 571.7500000000
     max 572.2500000000
     "out" 9.985600
    }
    IOPItemOpConvertorRange "317" {
     min 572.7500000000
     max 573.2500000000
     "out" 10.048900
    }
    IOPItemOpConvertorRange "318" {
     min 573.7500000000
     max 574.2500000000
     "out" 10.112400
    }
    IOPItemOpConvertorRange "319" {
     min 574.7500000000
     max 575.2500000000
     "out" 10.176100
    }
    IOPItemOpConvertorRange "320" {
     min 575.7500000000
     max 576.2500000000
     "out" 10.240000
    }
    IOPItemOpConvertorRange "321" {
     min 576.7500000000
     max 577.2500000000
     "out" 10.304100
    }
    IOPItemOpConvertorRange "322" {
     min 577.7500000000
     max 578.2500000000
     "out" 10.368400
    }
    IOPItemOpConvertorRange "323" {
     min 578.7500000000
     max 579.2500000000
     "out" 10.432900
    }
    IOPItemOpConvertorRange "324" {
     min 579.7500000000
     max 580.2500000000
     "out" 10.497600
    }
    IOPItemOpConvertorRange "325" {
     min 580.7500000000
     max 581.2500000000
     "out" 10.562500
    }
    IOPItemOpConvertorRange "326" {
     min 581.7500000000
     max 582.2500000000
     "out" 10.627600
    }
    IOPItemOpConvertorRange "327" {
     min 582.7500000000
     max 583.2500000000
     "out" 10.692900
    }
    IOPItemOpConvertorRange "328" {
     min 583.7500000000
     max 584.2500000000
     "out" 10.758400
    }
    IOPItemOpConvertorRange "329" {
     min 584.7500000000
     max 585.2500000000
     "out" 10.824100
    }
    IOPItemOpConvertorRange "330" {
     min 585.7500000000
     max 586.2500000000
     "out" 10.890000
    }
    IOPItemOpConvertorRange "331" {
     min 586.7500000000
     max 587.2500000000
     "out" 10.956100
    }
    IOPItemOpConvertorRange "332" {
     min 587.7500000000
     max 588.2500000000
     "out" 11.022400
    }
    IOPItemOpConvertorRange "333" {
     min 588.7500000000
     max 589.2500000000
     "out" 11.088900
    }
    IOPItemOpConvertorRange "334" {
     min 589.7500000000
     max 590.2500000000
     "out" 11.155600
    }
    IOPItemOpConvertorRange "335" {
     min 590.7500000000
     max 591.2500000000
     "out" 11.222500
    }
    IOPItemOpConvertorRange "336" {
     min 591.7500000000
     max 592.2500000000
     "out" 11.289600
    }
    IOPItemOpConvertorRange "337" {
     min 592.7500000000
     max 593.2500000000
     "out" 11.356900
    }
    IOPItemOpConvertorRange "338" {
     min 593.7500000000
     max 594.2500000000
     "out" 11.424400
    }
    IOPItemOpConvertorRange "339" {
     min 594.7500000000
     max 595.2500000000
     "out" 11.492100
    }
    IOPItemOpConvertorRange "340" {
     min 595.7500000000
     max 596.2500000000
     "out" 11.560000
    }
    IOPItemOpConvertorRange "341" {
     min 596.7500000000
     max 597.2500000000
     "out" 11.628100
    }
    IOPItemOpConvertorRange "342" {
     min 597.7500000000
     max 598.2500000000
     "out" 11.696400
    }
    IOPItemOpConvertorRange "343" {
     min 598.7500000000
     max 599.2500000000
     "out" 11.764900
    }
    IOPItemOpConvertorRange "344" {
     min 599.7500000000
     max 600.2500000000
     "out" 11.833600
    }
    IOPItemOpConvertorRange "345" {
     min 600.7500000000
     max 601.2500000000
     "out" 11.902500
    }
    IOPItemOpConvertorRange "346" {
     min 601.7500000000
     max 602.2500000000
     "out" 11.971600
    }
    IOPItemOpConvertorRange "347" {
     min 602.7500000000
     max 603.2500000000
     "out" 12.040900
    }
    IOPItemOpConvertorRange "348" {
     min 603.7500000000
     max 604.2500000000
     "out" 12.110400
    }
    IOPItemOpConvertorRange "349" {
     min 604.7500000000
     max 605.2500000000
     "out" 12.180100
    }
    IOPItemOpConvertorRange "350" {
     min 605.7500000000
     max 606.2500000000
     "out" 12.250000
    }
    IOPItemOpConvertorRange "351" {
     min 606.7500000000
     max 607.2500000000
     "out" 12.320100
    }
    IOPItemOpConvertorRange "352" {
     min 607.7500000000
     max 608.2500000000
     "out" 12.390400
    }
    IOPItemOpConvertorRange "353" {
     min 608.7500000000
     max 609.2500000000
     "out" 12.460900
    }
    IOPItemOpConvertorRange "354" {
     min 609.7500000000
     max 610.2500000000
     "out" 12.531600
    }
    IOPItemOpConvertorRange "355" {
     min 610.7500000000
     max 611.2500000000
     "out" 12.602500
    }
    IOPItemOpConvertorRange "356" {
     min 611.7500000000
     max 612.2500000000
     "out" 12.673600
    }
    IOPItemOpConvertorRange "357" {
     min 612.7500000000
     max 613.2500000000
     "out" 12.744900
    }
    IOPItemOpConvertorRange "358" {
     min 613.7500000000
     max 614.2500000000
     "out" 12.816400
    }
    IOPItemOpConvertorRange "359" {
     min 614.7500000000
     max 615.2500000000
     "out" 12.888100
    }
    IOPItemOpConvertorRange "360" {
     min 615.7500000000
     max 616.2500000000
     "out" 12.960000
    }
    IOPItemOpConvertorRange "361" {
     min 616.7500000000
     max 617.2500000000
     "out" 13.032100
    }
    IOPItemOpConvertorRange "362" {
     min 617.7500000000
     max 618.2500000000
     "out" 13.104400
    }
    IOPItemOpConvertorRange "363" {
     min 618.7500000000
     max 619.2500000000
     "out" 13.176900
    }
    IOPItemOpConvertorRange "364" {
     min 619.7500000000
     max 620.2500000000
     "out" 13.249600
    }
    IOPItemOpConvertorRange "365" {
     min 620.7500000000
     max 621.2500000000
     "out" 13.322500
    }
    IOPItemOpConvertorRange "366" {
     min 621.7500000000
     max 622.2500000000
     "out" 13.395600
    }
    IOPItemOpConvertorRange "367" {
     min 622.7500000000
     max 623.2500000000
     "out" 13.468900
    }
    IOPItemOpConvertorRange "368" {
     min 623.7500000000
     max 624.2500000000
     "out" 13.542400
    }
    IOPItemOpConvertorRange "369" {
     min 624.7500000000
     max 625.2500000000
     "out" 13.616100
    }
    IOPItemOpConvertorRange "370" {
     min 625.7500000000
     max 626.2500000000
     "out" 13.690000
    }
    IOPItemOpConvertorRange "371" {
     min 626.7500000000
     max 627.2500000000
     "out" 13.764100
    }
    IOPItemOpConvertorRange "372" {
     min 627.7500000000
     max 628.2500000000
     "out" 13.838400
    }
    IOPItemOpConvertorRange "373" {
     min 628.7500000000
     max 629.2500000000
     "out" 13.912900
    }
    IOPItemOpConvertorRange "374" {
     min 629.7500000000
     max 630.2500000000
     "out" 13.987600
    }
    IOPItemOpConvertorRange "375" {
     min 630.7500000000
     max 631.2500000000
     "out" 14.062500
    }
    IOPItemOpConvertorRange "376" {
     min 631.7500000000
     max 632.2500000000
     "out" 14.137600
    }
    IOPItemOpConvertorRange "377" {
     min 632.7500000000
     max 633.2500000000
     "out" 14.212900
    }
    IOPItemOpConvertorRange "378" {
     min 633.7500000000
     max 634.2500000000
     "out" 14.288400
    }
    IOPItemOpConvertorRange "379" {
     min 634.7500000000
     max 635.2500000000
     "out" 14.364100
    }
    IOPItemOpConvertorRange "380" {
     min 635.7500000000
     max 636.2500000000
     "out" 14.440000
    }
    IOPItemOpConvertorRange "381" {
     min 636.7500000000
     max 637.2500000000
     "out" 14.516100
    }
    IOPItemOpConvertorRange "382" {
     min 637.7500000000
     max 638.2500000000
     "out" 14.592400
    }
    IOPItemOpConvertorRange "383" {
     min 638.7500000000
     max 639.2500000000
     "out" 14.668900
    }
    IOPItemOpConvertorRange "384" {
     min 639.7500000000
     max 640.2500000000
     "out" 14.745600
    }
    IOPItemOpConvertorRange "385" {
     min 640.7500000000
     max 641.2500000000
     "out" 14.822500
    }
    IOPItemOpConvertorRange "386" {
     min 641.7500000000
     max 642.2500000000
     "out" 14.899600
    }
    IOPItemOpConvertorRange "387" {
     min 642.7500000000
     max 643.2500000000
     "out" 14.976900
    }
    IOPItemOpConvertorRange "388" {
     min 643.7500000000
     max 644.2500000000
     "out" 15.054400
    }
    IOPItemOpConvertorRange "389" {
     min 644.7500000000
     max 645.2500000000
     "out" 15.132100
    }
    IOPItemOpConvertorRange "390" {
     min 645.7500000000
     max 646.2500000000
     "out" 15.210000
    }
    IOPItemOpConvertorRange "391" {
     min 646.7500000000
     max 647.2500000000
     "out" 15.288100
    }
    IOPItemOpConvertorRange "392" {
     min 647.7500000000
     max 648.2500000000
     "out" 15.366400
    }
    IOPItemOpConvertorRange "393" {
     min 648.7500000000
     max 649.2500000000
     "out" 15.444900
    }
    IOPItemOpConvertorRange "394" {
     min 649.7500000000
     max 650.2500000000
     "out" 15.523600
    }
    IOPItemOpConvertorRange "395" {
     min 650.7500000000
     max 651.2500000000
     "out" 15.602500
    }
    IOPItemOpConvertorRange "396" {
     min 651.7500000000
     max 652.2500000000
     "out" 15.681600
    }
    IOPItemOpConvertorRange "397" {
     min 652.7500000000
     max 653.2500000000
     "out" 15.760900
    }
    IOPItemOpConvertorRange "398" {
     min 653.7500000000
     max 654.2500000000
     "out" 15.840400
    }
    IOPItemOpConvertorRange "399" {
     min 654.7500000000
     max 655.2500000000
     "out" 15.920100
    }
    IOPItemOpConvertorRange "400" {
     min 655.7500000000
     max 656.2500000000
     "out" 16.000000
    }
    IOPItemOpConvertorRange "401" {
     min 656.7500000000
     max 657.2500000000
     "out" 16.080100
    }
    IOPItemOpConvertorRange "402" {
     min 657.7500000000
     max 658.2500000000
     "out" 16.160400
    }
    IOPItemOpConvertorRange "403" {
     min 658.7500000000
     max 659.2500000000
     "out" 16.240900
    }
    IOPItemOpConvertorRange "404" {
     min 659.7500000000
     max 660.2500000000
     "out" 16.321600
    }
    IOPItemOpConvertorRange "405" {
     min 660.7500000000
     max 661.2500000000
     "out" 16.402500
    }
    IOPItemOpConvertorRange "406" {
     min 661.7500000000
     max 662.2500000000
     "out" 16.483600
    }
    IOPItemOpConvertorRange "407" {
     min 662.7500000000
     max 663.2500000000
     "out" 16.564900
    }
    IOPItemOpConvertorRange "408" {
     min 663.7500000000
     max 664.2500000000
     "out" 16.646400
    }
    IOPItemOpConvertorRange "409" {
     min 664.7500000000
     max 665.2500000000
     "out" 16.728100
    }
    IOPItemOpConvertorRange "410" {
     min 665.7500000000
     max 666.2500000000
     "out" 16.810000
    }
    IOPItemOpConvertorRange "411" {
     min 666.7500000000
     max 667.2500000000
     "out" 16.892100
    }
    IOPItemOpConvertorRange "412" {
     min 667.7500000000
     max 668.2500000000
     "out" 16.974400
    }
    IOPItemOpConvertorRange "413" {
     min 668.7500000000
     max 669.2500000000
     "out" 17.056900
    }
    IOPItemOpConvertorRange "414" {
     min 669.7500000000
     max 670.2500000000
     "out" 17.139600
    }
    IOPItemOpConvertorRange "415" {
     min 670.7500000000
     max 671.2500000000
     "out" 17.222500
    }
    IOPItemOpConvertorRange "416" {
     min 671.7500000000
     max 672.2500000000
     "out" 17.305600
    }
    IOPItemOpConvertorRange "417" {
     min 672.7500000000
     max 673.2500000000
     "out" 17.388900
    }
    IOPItemOpConvertorRange "418" {
     min 673.7500000000
     max 674.2500000000
     "out" 17.472400
    }
    IOPItemOpConvertorRange "419" {
     min 674.7500000000
     max 675.2500000000
     "out" 17.556100
    }
    IOPItemOpConvertorRange "420" {
     min 675.7500000000
     max 676.2500000000
     "out" 17.640000
    }
    IOPItemOpConvertorRange "421" {
     min 676.7500000000
     max 677.2500000000
     "out" 17.724100
    }
    IOPItemOpConvertorRange "422" {
     min 677.7500000000
     max 678.2500000000
     "out" 17.808400
    }
    IOPItemOpConvertorRange "423" {
     min 678.7500000000
     max 679.2500000000
     "out" 17.892900
    }
    IOPItemOpConvertorRange "424" {
     min 679.7500000000
     max 680.2500000000
     "out" 17.977600
    }
    IOPItemOpConvertorRange "425" {
     min 680.7500000000
     max 681.2500000000
     "out" 18.062500
    }
    IOPItemOpConvertorRange "426" {
     min 681.7500000000
     max 682.2500000000
     "out" 18.147600
    }
    IOPItemOpConvertorRange "427" {
     min 682.7500000000
     max 683.2500000000
     "out" 18.232900
    }
    IOPItemOpConvertorRange "428" {
     min 683.7500000000
     max 684.2500000000
     "out" 18.318400
    }
    IOPItemOpConvertorRange "429" {
     min 684.7500000000
     max 685.2500000000
     "out" 18.404100
    }
    IOPItemOpConvertorRange "430" {
     min 685.7500000000
     max 686.2500000000
     "out" 18.490000
    }
    IOPItemOpConvertorRange "431" {
     min 686.7500000000
     max 687.2500000000
     "out" 18.576100
    }
    IOPItemOpConvertorRange "432" {
     min 687.7500000000
     max 688.2500000000
     "out" 18.662400
    }
    IOPItemOpConvertorRange "433" {
     min 688.7500000000
     max 689.2500000000
     "out" 18.748900
    }
    IOPItemOpConvertorRange "434" {
     min 689.7500000000
     max 690.2500000000
     "out" 18.835600
    }
    IOPItemOpConvertorRange "435" {
     min 690.7500000000
     max 691.2500000000
     "out" 18.922500
    }
    IOPItemOpConvertorRange "436" {
     min 691.7500000000
     max 692.2500000000
     "out" 19.009600
    }
    IOPItemOpConvertorRange "437" {
     min 692.7500000000
     max 693.2500000000
     "out" 19.096900
    }
    IOPItemOpConvertorRange "438" {
     min 693.7500000000
     max 694.2500000000
     "out" 19.184400
    }
    IOPItemOpConvertorRange "439" {
     min 694.7500000000
     max 695.2500000000
     "out" 19.272100
    }
    IOPItemOpConvertorRange "440" {
     min 695.7500000000
     max 696.2500000000
     "out" 19.360000
    }
    IOPItemOpConvertorRange "441" {
     min 696.7500000000
     max 697.2500000000
     "out" 19.448100
    }
    IOPItemOpConvertorRange "442" {
     min 697.7500000000
     max 698.2500000000
     "out" 19.536400
    }
    IOPItemOpConvertorRange "443" {
     min 698.7500000000
     max 699.2500000000
     "out" 19.624900
    }
    IOPItemOpConvertorRange "444" {
     min 699.7500000000
     max 700.2500000000
     "out" 19.713600
    }
    IOPItemOpConvertorRange "445" {
     min 700.7500000000
     max 701.2500000000
     "out" 19.802500
    }
    IOPItemOpConvertorRange "446" {
     min 701.7500000000
     max 702.2500000000
     "out" 19.891600
    }
    IOPItemOpConvertorRange "447" {
     min 702.7500000000
     max 703.2500000000
     "out" 19.980900
    }
    IOPItemOpConvertorRange "448" {
     min 703.7500000000
     max 704.2500000000
     "out" 20.070400
    }
    IOPItemOpConvertorRange "449" {
     min 704.7500000000
     max 705.2500000000
     "out" 20.160100
    }
    IOPItemOpConvertorRange "450" {
     min 705.7500000000
     max 706.2500000000
     "out" 20.250000
    }
    IOPItemOpConvertorRange "451" {
     min 706.7500000000
     max 707.2500000000
     "out" 20.340100
    }
    IOPItemOpConvertorRange "452" {
     min 707.7500000000
     max 708.2500000000
     "out" 20.430400
    }
    IOPItemOpConvertorRange "453" {
     min 708.7500000000
     max 709.2500000000
     "out" 20.520900
    }
    IOPItemOpConvertorRange "454" {
     min 709.7500000000
     max 710.2500000000
     "out" 20.611600
    }
    IOPItemOpConvertorRange "455" {
     min 710.7500000000
     max 711.2500000000
     "out" 20.702500
    }
    IOPItemOpConvertorRange "456" {
     min 711.7500000000
     max 712.2500000000
     "out" 20.793600
    }
    IOPItemOpConvertorRange "457" {
     min 712.7500000000
     max 713.2500000000
     "out" 20.884900
    }
    IOPItemOpConvertorRange "458" {
     min 713.7500000000
     max 714.2500000000
     "out" 20.976400
    }
    IOPItemOpConvertorRange "459" {
     min 714.7500000000
     max 715.2500000000
     "out" 21.068100
    }
    IOPItemOpConvertorRange "460" {
     min 715.7500000000
     max 716.2500000000
     "out" 21.160000
    }
    IOPItemOpConvertorRange "461" {
     min 716.7500000000
     max 717.2500000000
     "out" 21.252100
    }
    IOPItemOpConvertorRange "462" {
     min 717.7500000000
     max 718.2500000000
     "out" 21.344400
    }
    IOPItemOpConvertorRange "463" {
     min 718.7500000000
     max 719.2500000000
     "out" 21.436900
    }
    IOPItemOpConvertorRange "464" {
     min 719.7500000000
     max 720.2500000000
     "out" 21.529600
    }
    IOPItemOpConvertorRange "465" {
     min 720.7500000000
     max 721.2500000000
     "out" 21.622500
    }
    IOPItemOpConvertorRange "466" {
     min 721.7500000000
     max 722.2500000000
     "out" 21.715600
    }
    IOPItemOpConvertorRange "467" {
     min 722.7500000000
     max 723.2500000000
     "out" 21.808900
    }
    IOPItemOpConvertorRange "468" {
     min 723.7500000000
     max 724.2500000000
     "out" 21.902400
    }
    IOPItemOpConvertorRange "469" {
     min 724.7500000000
     max 725.2500000000
     "out" 21.996100
    }
    IOPItemOpConvertorRange "470" {
     min 725.7500000000
     max 726.2500000000
     "out" 22.090000
    }
    IOPItemOpConvertorRange "471" {
     min 726.7500000000
     max 727.2500000000
     "out" 22.184100
    }
    IOPItemOpConvertorRange "472" {
     min 727.7500000000
     max 728.2500000000
     "out" 22.278400
    }
    IOPItemOpConvertorRange "473" {
     min 728.7500000000
     max 729.2500000000
     "out" 22.372900
    }
    IOPItemOpConvertorRange "474" {
     min 729.7500000000
     max 730.2500000000
     "out" 22.467600
    }
    IOPItemOpConvertorRange "475" {
     min 730.7500000000
     max 731.2500000000
     "out" 22.562500
    }
    IOPItemOpConvertorRange "476" {
     min 731.7500000000
     max 732.2500000000
     "out" 22.657600
    }
    IOPItemOpConvertorRange "477" {
     min 732.7500000000
     max 733.2500000000
     "out" 22.752900
    }
    IOPItemOpConvertorRange "478" {
     min 733.7500000000
     max 734.2500000000
     "out" 22.848400
    }
    IOPItemOpConvertorRange "479" {
     min 734.7500000000
     max 735.2500000000
     "out" 22.944100
    }
    IOPItemOpConvertorRange "480" {
     min 735.7500000000
     max 736.2500000000
     "out" 23.040000
    }
    IOPItemOpConvertorRange "481" {
     min 736.7500000000
     max 737.2500000000
     "out" 23.136100
    }
    IOPItemOpConvertorRange "482" {
     min 737.7500000000
     max 738.2500000000
     "out" 23.232400
    }
    IOPItemOpConvertorRange "483" {
     min 738.7500000000
     max 739.2500000000
     "out" 23.328900
    }
    IOPItemOpConvertorRange "484" {
     min 739.7500000000
     max 740.2500000000
     "out" 23.425600
    }
    IOPItemOpConvertorRange "485" {
     min 740.7500000000
     max 741.2500000000
     "out" 23.522500
    }
    IOPItemOpConvertorRange "486" {
     min 741.7500000000
     max 742.2500000000
     "out" 23.619600
    }
    IOPItemOpConvertorRange "487" {
     min 742.7500000000
     max 743.2500000000
     "out" 23.716900
    }
    IOPItemOpConvertorRange "488" {
     min 743.7500000000
     max 744.2500000000
     "out" 23.814400
    }
    IOPItemOpConvertorRange "489" {
     min 744.7500000000
     max 745.2500000000
     "out" 23.912100
    }
    IOPItemOpConvertorRange "490" {
     min 745.7500000000
     max 746.2500000000
     "out" 24.010000
    }
    IOPItemOpConvertorRange "491" {
     min 746.7500000000
     max 747.2500000000
     "out" 24.108100
    }
    IOPItemOpConvertorRange "492" {
     min 747.7500000000
     max 748.2500000000
     "out" 24.206400
    }
    IOPItemOpConvertorRange "493" {
     min 748.7500000000
     max 749.2500000000
     "out" 24.304900
    }
    IOPItemOpConvertorRange "494" {
     min 749.7500000000
     max 750.2500000000
     "out" 24.403600
    }
    IOPItemOpConvertorRange "495" {
     min 750.7500000000
     max 751.2500000000
     "out" 24.502500
    }
    IOPItemOpConvertorRange "496" {
     min 751.7500000000
     max 752.2500000000
     "out" 24.601600
    }
    IOPItemOpConvertorRange "497" {
     min 752.7500000000
     max 753.2500000000
     "out" 24.700900
    }
    IOPItemOpConvertorRange "498" {
     min 753.7500000000
     max 754.2500000000
     "out" 24.800400
    }
    IOPItemOpConvertorRange "499" {
     min 754.7500000000
     max 755.2500000000
     "out" 24.900100
    }
    IOPItemOpConvertorRange "500" {
     min 755.7500000000
     max 756.2500000000
     "out" 25.000000
    }
   }
  }
 }
 Outputs {
  IOPItemOutputClass {
   id 4
   name "Player gain"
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

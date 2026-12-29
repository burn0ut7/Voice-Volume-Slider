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
     min 0.001953601837
     max 0.0020433664
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "1" {
     min 0.002075672150
     max 0.0021654367
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "2" {
     min 0.002197742462
     max 0.0022875071
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "3" {
     min 0.002319812775
     max 0.0024095774
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "4" {
     min 0.002441883087
     max 0.0025316477
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "5" {
     min 0.002563953400
     max 0.0026537180
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "6" {
     min 0.002686023712
     max 0.0027757883
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "7" {
     min 0.002808094025
     max 0.0028978586
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "8" {
     min 0.002930164337
     max 0.0030199289
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "9" {
     min 0.003052234650
     max 0.0031419992
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "10" {
     min 0.003174304962
     max 0.0032640696
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "11" {
     min 0.003296375275
     max 0.0033861399
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "12" {
     min 0.003418445587
     max 0.0035082102
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "13" {
     min 0.003540515900
     max 0.0036302805
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "14" {
     min 0.003662586212
     max 0.0037523508
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "15" {
     min 0.003784656525
     max 0.0038744211
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "16" {
     min 0.003906726837
     max 0.0039964914
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "17" {
     min 0.004028797150
     max 0.0041185617
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "18" {
     min 0.004150867462
     max 0.0042406321
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "19" {
     min 0.004272937775
     max 0.0043627024
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "20" {
     min 0.004395008087
     max 0.0044847727
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "21" {
     min 0.004517078400
     max 0.0046068430
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "22" {
     min 0.004639148712
     max 0.0047289133
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "23" {
     min 0.004761219025
     max 0.0048509836
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "24" {
     min 0.004883289337
     max 0.0049730539
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "25" {
     min 0.005005359650
     max 0.0050951242
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "26" {
     min 0.005371570587
     max 0.0054613352
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "27" {
     min 0.005493640900
     max 0.0055834055
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "28" {
     min 0.005615711212
     max 0.0057054758
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "29" {
     min 0.005737781525
     max 0.0058275461
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "30" {
     min 0.005859851837
     max 0.0059496164
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "31" {
     min 0.005981922150
     max 0.0060716867
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "32" {
     min 0.006103992462
     max 0.0061937571
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "33" {
     min 0.006226062775
     max 0.0063158274
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "34" {
     min 0.006348133087
     max 0.0064378977
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "35" {
     min 0.006470203400
     max 0.0065599680
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "36" {
     min 0.006592273712
     max 0.0066820383
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "37" {
     min 0.006714344025
     max 0.0068041086
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "38" {
     min 0.006836414337
     max 0.0069261789
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "39" {
     min 0.006958484650
     max 0.0070482492
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "40" {
     min 0.007080554962
     max 0.0071703196
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "41" {
     min 0.007202625275
     max 0.0072923899
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "42" {
     min 0.007324695587
     max 0.0074144602
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "43" {
     min 0.007446765900
     max 0.0075365305
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "44" {
     min 0.007568836212
     max 0.0076586008
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "45" {
     min 0.007690906525
     max 0.0077806711
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "46" {
     min 0.007812976837
     max 0.0079027414
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "47" {
     min 0.007935047150
     max 0.0080248117
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "48" {
     min 0.008057117462
     max 0.0081468821
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "49" {
     min 0.008179187775
     max 0.0082689524
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "50" {
     min 0.008301258087
     max 0.0083910227
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "51" {
     min 0.008423328400
     max 0.0085130930
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "52" {
     min 0.011719226837
     max 0.011808991400
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "53" {
     min 0.011841297150
     max 0.011931061700
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "54" {
     min 0.011963367462
     max 0.012053132100
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "55" {
     min 0.012085437775
     max 0.012175202400
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "56" {
     min 0.012207508087
     max 0.012297272700
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "57" {
     min 0.012329578400
     max 0.012419343000
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "58" {
     min 0.012451648712
     max 0.012541413300
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "59" {
     min 0.012573719025
     max 0.012663483600
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "60" {
     min 0.012695789337
     max 0.012785553900
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "61" {
     min 0.012817859650
     max 0.012907624200
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "62" {
     min 0.012939929962
     max 0.013029694600
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "63" {
     min 0.013062000275
     max 0.013151764900
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "64" {
     min 0.013184070587
     max 0.013273835200
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "65" {
     min 0.013306140900
     max 0.013395905500
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "66" {
     min 0.013428211212
     max 0.013517975800
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "67" {
     min 0.013550281525
     max 0.013640046100
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "68" {
     min 0.013672351837
     max 0.013762116400
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "69" {
     min 0.013794422150
     max 0.013884186700
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "70" {
     min 0.013916492462
     max 0.014006257100
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "71" {
     min 0.014038562775
     max 0.014128327400
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "72" {
     min 0.014160633087
     max 0.014250397700
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "73" {
     min 0.014282703400
     max 0.014372468000
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "74" {
     min 0.014404773712
     max 0.014494538300
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "75" {
     min 0.014526844025
     max 0.014616608600
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "76" {
     min 0.014648914337
     max 0.014738678900
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "77" {
     min 0.014770984650
     max 0.014860749200
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "78" {
     min 0.015137195587
     max 0.015226960200
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "79" {
     min 0.015259265900
     max 0.015349030500
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "80" {
     min 0.015381336212
     max 0.015471100800
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "81" {
     min 0.015503406525
     max 0.015593171100
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "82" {
     min 0.015625476837
     max 0.015715241400
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "83" {
     min 0.015747547150
     max 0.015837311700
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "84" {
     min 0.015869617462
     max 0.015959382100
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "85" {
     min 0.015991687775
     max 0.016081452400
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "86" {
     min 0.016113758087
     max 0.016203522700
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "87" {
     min 0.016235828400
     max 0.016325593000
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "88" {
     min 0.016357898712
     max 0.016447663300
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "89" {
     min 0.016479969025
     max 0.016569733600
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "90" {
     min 0.016602039337
     max 0.016691803900
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "91" {
     min 0.016724109650
     max 0.016813874200
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "92" {
     min 0.016846179962
     max 0.016935944600
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "93" {
     min 0.016968250275
     max 0.017058014900
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "94" {
     min 0.017090320587
     max 0.017180085200
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "95" {
     min 0.017212390900
     max 0.017302155500
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "96" {
     min 0.017334461212
     max 0.017424225800
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "97" {
     min 0.017456531525
     max 0.017546296100
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "98" {
     min 0.017578601837
     max 0.017668366400
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "99" {
     min 0.017700672150
     max 0.017790436700
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "100" {
     min 0.017822742462
     max 0.017912507100
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "101" {
     min 0.017944812775
     max 0.018034577400
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "102" {
     min 0.018066883087
     max 0.018156647700
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "103" {
     min 0.018188953400
     max 0.018278718000
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "104" {
     min 0.023560047150
     max 0.030851900578
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "105" {
     min 0.031372547150
     max 0.038664400578
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "106" {
     min 0.039185047150
     max 0.046476900578
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "107" {
     min 0.046997547150
     max 0.054289400578
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "108" {
     min 0.054810047150
     max 0.062101900578
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "109" {
     min 0.062622547150
     max 0.069914400578
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "110" {
     min 0.070435047150
     max 0.077726900578
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "111" {
     min 0.078247547150
     max 0.085539400578
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "112" {
     min 0.086060047150
     max 0.093351900578
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "113" {
     min 0.093872547150
     max 0.101164400578
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "114" {
     min 0.101685047150
     max 0.108976900578
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "115" {
     min 0.109497547150
     max 0.116789400578
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "116" {
     min 0.117310047150
     max 0.124601900578
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "117" {
     min 0.125122547150
     max 0.132414400578
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "118" {
     min 0.132935047150
     max 0.140226900578
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "119" {
     min 0.140747547150
     max 0.148039400578
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "120" {
     min 0.148560047150
     max 0.155851900578
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "121" {
     min 0.156372547150
     max 0.163664400578
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "122" {
     min 0.164185047150
     max 0.171476900578
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "123" {
     min 0.171997547150
     max 0.179289400578
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "124" {
     min 0.179810047150
     max 0.187101900578
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "125" {
     min 0.187622547150
     max 0.194914400578
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "126" {
     min 0.195435047150
     max 0.202726900578
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "127" {
     min 0.203247547150
     max 0.210539400578
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "128" {
     min 0.211060047150
     max 0.218351900578
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "129" {
     min 0.218872547150
     max 0.226164400578
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "130" {
     min 0.226685047150
     max 0.233976900578
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "131" {
     min 0.234497547150
     max 0.241789400578
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "132" {
     min 0.242310047150
     max 0.249601900578
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "133" {
     min 0.250122547150
     max 0.257414400578
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "134" {
     min 0.257935047150
     max 0.265226900578
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "135" {
     min 0.265747547150
     max 0.273039400578
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "136" {
     min 0.273560047150
     max 0.280851900578
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "137" {
     min 0.281372547150
     max 0.288664400578
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "138" {
     min 0.289185047150
     max 0.296476900578
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "139" {
     min 0.296997547150
     max 0.304289400578
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "140" {
     min 0.304810047150
     max 0.312101900578
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "141" {
     min 0.312622547150
     max 0.319914400578
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "142" {
     min 0.320435047150
     max 0.327726900578
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "143" {
     min 0.328247547150
     max 0.335539400578
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "144" {
     min 0.336060047150
     max 0.343351900578
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "145" {
     min 0.343872547150
     max 0.351164400578
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "146" {
     min 0.351685047150
     max 0.358976900578
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "147" {
     min 0.359497547150
     max 0.366789400578
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "148" {
     min 0.367310047150
     max 0.374601900578
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "149" {
     min 0.375122547150
     max 0.382414400578
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "150" {
     min 0.382935047150
     max 0.390226900578
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "151" {
     min 0.390747547150
     max 0.398039400578
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "152" {
     min 0.398560047150
     max 0.405851900578
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "153" {
     min 0.406372547150
     max 0.413664400578
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "154" {
     min 0.414185047150
     max 0.421476900578
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "155" {
     min 0.421997547150
     max 0.429289400578
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "156" {
     min 0.570435047150
     max 0.577726900578
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "157" {
     min 0.578247547150
     max 0.585539400578
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "158" {
     min 0.586060047150
     max 0.593351900578
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "159" {
     min 0.593872547150
     max 0.601164400578
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "160" {
     min 0.601685047150
     max 0.608976900578
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "161" {
     min 0.609497547150
     max 0.616789400578
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "162" {
     min 0.617310047150
     max 0.624601900578
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "163" {
     min 0.625122547150
     max 0.632414400578
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "164" {
     min 0.632935047150
     max 0.640226900578
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "165" {
     min 0.640747547150
     max 0.648039400578
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "166" {
     min 0.648560047150
     max 0.655851900578
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "167" {
     min 0.656372547150
     max 0.663664400578
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "168" {
     min 0.664185047150
     max 0.671476900578
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "169" {
     min 0.671997547150
     max 0.679289400578
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "170" {
     min 0.679810047150
     max 0.687101900578
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "171" {
     min 0.687622547150
     max 0.694914400578
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "172" {
     min 0.695435047150
     max 0.702726900578
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "173" {
     min 0.703247547150
     max 0.710539400578
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "174" {
     min 0.711060047150
     max 0.718351900578
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "175" {
     min 0.718872547150
     max 0.726164400578
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "176" {
     min 0.726685047150
     max 0.733976900578
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "177" {
     min 0.734497547150
     max 0.741789400578
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "178" {
     min 0.742310047150
     max 0.749601900578
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "179" {
     min 0.750122547150
     max 0.757414400578
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "180" {
     min 0.757935047150
     max 0.765226900578
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "181" {
     min 0.765747547150
     max 0.773039400578
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "182" {
     min 0.773560047150
     max 0.780851900578
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "183" {
     min 0.781372547150
     max 0.788664400578
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "184" {
     min 0.789185047150
     max 0.796476900578
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "185" {
     min 0.796997547150
     max 0.804289400578
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "186" {
     min 0.804810047150
     max 0.812101900578
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "187" {
     min 0.812622547150
     max 0.819914400578
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "188" {
     min 0.820435047150
     max 0.827726900578
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "189" {
     min 0.828247547150
     max 0.835539400578
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "190" {
     min 0.836060047150
     max 0.843351900578
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "191" {
     min 0.843872547150
     max 0.851164400578
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "192" {
     min 0.851685047150
     max 0.858976900578
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "193" {
     min 0.859497547150
     max 0.866789400578
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "194" {
     min 0.867310047150
     max 0.874601900578
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "195" {
     min 0.875122547150
     max 0.882414400578
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "196" {
     min 0.882935047150
     max 0.890226900578
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "197" {
     min 0.890747547150
     max 0.898039400578
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "198" {
     min 0.898560047150
     max 0.905851900578
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "199" {
     min 0.906372547150
     max 0.913664400578
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "200" {
     min 0.914185047150
     max 0.921476900578
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "201" {
     min 0.921997547150
     max 0.929289400578
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "202" {
     min 0.929810047150
     max 0.937101900578
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "203" {
     min 0.937622547150
     max 0.944914400578
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "204" {
     min 0.945435047150
     max 0.952726900578
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "205" {
     min 0.953247547150
     max 0.960539400578
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "206" {
     min 0.961060047150
     max 0.968351900578
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "207" {
     min 0.968872547150
     max 0.976164400578
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "208" {
     min 0.981689929962
     max 0.981779694600
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "209" {
     min 0.981812000275
     max 0.981901764900
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "210" {
     min 0.981934070587
     max 0.982023835200
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "211" {
     min 0.982056140900
     max 0.982145905500
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "212" {
     min 0.982178211212
     max 0.982267975800
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "213" {
     min 0.982300281525
     max 0.982390046100
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "214" {
     min 0.982422351837
     max 0.982512116400
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "215" {
     min 0.982544422150
     max 0.982634186700
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "216" {
     min 0.982666492462
     max 0.982756257100
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "217" {
     min 0.982788562775
     max 0.982878327400
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "218" {
     min 0.982910633087
     max 0.983000397700
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "219" {
     min 0.983032703400
     max 0.983122468000
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "220" {
     min 0.983154773712
     max 0.983244538300
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "221" {
     min 0.983276844025
     max 0.983366608600
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "222" {
     min 0.983398914337
     max 0.983488678900
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "223" {
     min 0.983520984650
     max 0.983610749200
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "224" {
     min 0.983643054962
     max 0.983732819600
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "225" {
     min 0.983765125275
     max 0.983854889900
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "226" {
     min 0.983887195587
     max 0.983976960200
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "227" {
     min 0.984009265900
     max 0.984099030500
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "228" {
     min 0.984131336212
     max 0.984221100800
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "229" {
     min 0.984253406525
     max 0.984343171100
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "230" {
     min 0.984375476837
     max 0.984465241400
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "231" {
     min 0.984497547150
     max 0.984587311700
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "232" {
     min 0.984619617462
     max 0.984709382100
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "233" {
     min 0.984741687775
     max 0.984831452400
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "234" {
     min 0.985107898712
     max 0.985197663300
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "235" {
     min 0.985229969025
     max 0.985319733600
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "236" {
     min 0.985352039337
     max 0.985441803900
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "237" {
     min 0.985474109650
     max 0.985563874200
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "238" {
     min 0.985596179962
     max 0.985685944600
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "239" {
     min 0.985718250275
     max 0.985808014900
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "240" {
     min 0.985840320587
     max 0.985930085200
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "241" {
     min 0.985962390900
     max 0.986052155500
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "242" {
     min 0.986084461212
     max 0.986174225800
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "243" {
     min 0.986206531525
     max 0.986296296100
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "244" {
     min 0.986328601837
     max 0.986418366400
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "245" {
     min 0.986450672150
     max 0.986540436700
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "246" {
     min 0.986572742462
     max 0.986662507100
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "247" {
     min 0.986694812775
     max 0.986784577400
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "248" {
     min 0.986816883087
     max 0.986906647700
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "249" {
     min 0.986938953400
     max 0.987028718000
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "250" {
     min 0.987061023712
     max 0.987150788300
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "251" {
     min 0.987183094025
     max 0.987272858600
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "252" {
     min 0.987305164337
     max 0.987394928900
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "253" {
     min 0.987427234650
     max 0.987516999200
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "254" {
     min 0.987549304962
     max 0.987639069600
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "255" {
     min 0.987671375275
     max 0.987761139900
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "256" {
     min 0.987793445587
     max 0.987883210200
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "257" {
     min 0.987915515900
     max 0.988005280500
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "258" {
     min 0.988037586212
     max 0.988127350800
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "259" {
     min 0.988159656525
     max 0.988249421100
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "260" {
     min 0.991455554962
     max 0.9915453196
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "261" {
     min 0.991577625275
     max 0.9916673899
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "262" {
     min 0.991699695587
     max 0.9917894602
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "263" {
     min 0.991821765900
     max 0.9919115305
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "264" {
     min 0.991943836212
     max 0.9920336008
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "265" {
     min 0.992065906525
     max 0.9921556711
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "266" {
     min 0.992187976837
     max 0.9922777414
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "267" {
     min 0.992310047150
     max 0.9923998117
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "268" {
     min 0.992432117462
     max 0.9925218821
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "269" {
     min 0.992554187775
     max 0.9926439524
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "270" {
     min 0.992676258087
     max 0.9927660227
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "271" {
     min 0.992798328400
     max 0.9928880930
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "272" {
     min 0.992920398712
     max 0.9930101633
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "273" {
     min 0.993042469025
     max 0.9931322336
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "274" {
     min 0.993164539337
     max 0.9932543039
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "275" {
     min 0.993286609650
     max 0.9933763742
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "276" {
     min 0.993408679962
     max 0.9934984446
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "277" {
     min 0.993530750275
     max 0.9936205149
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "278" {
     min 0.993652820587
     max 0.9937425852
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "279" {
     min 0.993774890900
     max 0.9938646555
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "280" {
     min 0.993896961212
     max 0.9939867258
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "281" {
     min 0.994019031525
     max 0.9941087961
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "282" {
     min 0.994141101837
     max 0.9942308664
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "283" {
     min 0.994263172150
     max 0.9943529367
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "284" {
     min 0.994385242462
     max 0.9944750071
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "285" {
     min 0.994507312775
     max 0.9945970774
     "out" 0.000000000
    }
    IOPItemOpConvertorRange "286" {
     min 0.994873523712
     max 0.9949632883
     "out" 1.118033989
    }
    IOPItemOpConvertorRange "287" {
     min 0.994995594025
     max 0.9950853586
     "out" 1.072380529
    }
    IOPItemOpConvertorRange "288" {
     min 0.995117664337
     max 0.9952074289
     "out" 1.024695077
    }
    IOPItemOpConvertorRange "289" {
     min 0.995239734650
     max 0.9953294992
     "out" 1.000000000
    }
    IOPItemOpConvertorRange "290" {
     min 0.995361804962
     max 0.9954515696
     "out" 0.774596669
    }
    IOPItemOpConvertorRange "291" {
     min 0.995483875275
     max 0.9955736399
     "out" 0.670820393
    }
    IOPItemOpConvertorRange "292" {
     min 0.995605945587
     max 0.9956957102
     "out" 0.547722558
    }
    IOPItemOpConvertorRange "293" {
     min 0.995728015900
     max 0.9958177805
     "out" 0.447213595
    }
    IOPItemOpConvertorRange "294" {
     min 0.995850086212
     max 0.9959398508
     "out" 0.353553391
    }
    IOPItemOpConvertorRange "295" {
     min 0.995972156525
     max 0.9960619211
     "out" 0.282842712
    }
    IOPItemOpConvertorRange "296" {
     min 0.996094226837
     max 0.9961839914
     "out" 0.223606798
    }
    IOPItemOpConvertorRange "297" {
     min 0.996216297150
     max 0.9963060617
     "out" 0.173205081
    }
    IOPItemOpConvertorRange "298" {
     min 0.996338367462
     max 0.9964281321
     "out" 0.134164079
    }
    IOPItemOpConvertorRange "299" {
     min 0.996460437775
     max 0.9965502024
     "out" 0.100000000
    }
    IOPItemOpConvertorRange "300" {
     min 0.996582508087
     max 0.9966722727
     "out" 0.074833148
    }
    IOPItemOpConvertorRange "301" {
     min 0.996704578400
     max 0.9967943430
     "out" 0.054772256
    }
    IOPItemOpConvertorRange "302" {
     min 0.996826648712
     max 0.9969164133
     "out" 0.042426407
    }
    IOPItemOpConvertorRange "303" {
     min 0.996948719025
     max 0.9970384836
     "out" 0.031622777
    }
    IOPItemOpConvertorRange "304" {
     min 0.997070789337
     max 0.9971605539
     "out" 0.023664319
    }
    IOPItemOpConvertorRange "305" {
     min 0.997192859650
     max 0.9972826242
     "out" 0.017888544
    }
    IOPItemOpConvertorRange "306" {
     min 0.997314929962
     max 0.9974046946
     "out" 0.013416408
    }
    IOPItemOpConvertorRange "307" {
     min 0.997437000275
     max 0.9975267649
     "out" 0.010000000
    }
    IOPItemOpConvertorRange "308" {
     min 0.997559070587
     max 0.9976488352
     "out" 0.007483315
    }
    IOPItemOpConvertorRange "309" {
     min 0.997681140900
     max 0.9977709055
     "out" 0.005477226
    }
    IOPItemOpConvertorRange "310" {
     min 0.997803211212
     max 0.9978929758
     "out" 0.004000000
    }
    IOPItemOpConvertorRange "311" {
     min 0.997925281525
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

# Hamon native-port map
63 files, 490 unique engine commands, 27 variables written, 56 read, 79 external functions.
## Engine commands used (name -> kind, handler RVA)
- `abs` unary 0x2c4fd0
- `acctime` nular 0x8880b0
- `acos` unary 0x2c4d10
- `action` unary 0x542a30
- `activatedaddons` nular 0x8866f0
- `addbackpack` binary 0x812f70
- `addbackpackcargoglobal` binary 0x81a0b0
- `addbackpackglobal` binary 0x813090
- `addcamshake` unary 0x7e7110
- `addcuratoraddons` binary 0x8050a0
- `addcuratoreditableobjects` binary 0x8057b0
- `addeventhandler` binary 0x17cf10
- `addforce` binary 0x19d2c0
- `addhandgunitem` binary 0x81a8f0
- `addheadgear` binary 0x824680
- `additem` binary 0x81a3e0
- `additemcargoglobal` binary 0x81a6a0
- `addmagazine` binary 0x81ae20
- `addmagazineammocargo` binary 0x81b1b0
- `addmagazinecargoglobal` binary 0x81bbe0
- `addmagazines` binary 0x81c270
- `addmissioneventhandler` unary 0x17a6b0
- `addprimaryweaponitem` binary 0x81a920
- `addsecondaryweaponitem` binary 0x81a950
- `addvest` binary 0x824f50
- `addwaypoint` binary 0x8d7d30
- `addweapon` binary 0x81c5d0
- `addweaponwithattachmentscargoglobal` binary 0x81cf20
- `admin` unary 0x8949e0
- `agltoasl` unary 0x51c3f0
- `aimpos` unary 0x512e10
- `alive` unary 0x507c40
- `alldead` nular 0x888240
- `alldeadmen` nular 0x8883d0
- `allmines` nular 0x87c2a0
- `allowdamage` binary 0x508130
- `allplayers` nular 0x888c50
- `allturrets` unary 0x47f2f0
- `allunits` nular 0x889380
- `allusers` nular 0x87a370
- `ammo` binary 0x508330
- `and` binary 0x2c6300
- `animatesource` binary 0x897790
- `animationsourcephase` binary 0x897840
- `apply` binary 0x2d8fb0
- `arrayintersect` binary 0x2daa40
- `asin` unary 0x2c4df0
- `asltoagl` unary 0x51c510
- `assigncurator` binary 0x806d70
- `assigneditems` unary 0x81d400
- `assignedtarget` unary 0x1c44f0
- `atan2` binary 0x2c6090
- `attachedto` unary 0x462f70
- `attachto` binary 0x508cf0
- `backpack` unary 0x81e2c0
- `backpackcargo` unary 0x81dfb0
- `backpackcontainer` unary 0x81dfd0
- `backpacks` unary 0x8200d0
- `behaviour` unary 0x509370
- `binocular` unary 0x820140
- `boundingboxreal` unary 0x50d230
- `break` nular 0x883df0
- `call` unary 0x2e4e80
- `camcommit` binary 0x7e7360
- `camcreate` binary 0x7e7830
- `camdestroy` unary 0x7e7a30
- `cameraeffect` binary 0x7ea4f0
- `cameraon` nular 0x886b30
- `cameraview` nular 0x891fe0
- `camsetfov` binary 0x7e8800
- `camsetpos` binary 0x7e8a50
- `camsettarget` binary 0x7e8be0
- `canadd` binary 0x81e3a0
- `captive` unary 0x5095d0
- `case` unary 0x2ebae0
- `ceil` unary 0x2c6880
- `checkvisibility` binary 0x465dc0
- `civilian` nular 0x892a40
- `classname` unary 0xce6d50
- `clearallitemsfrombackpack` unary 0x81e4f0
- `clearbackpackcargoglobal` unary 0x81e600
- `clearitemcargoglobal` unary 0x81e700
- `clearmagazinecargoglobal` unary 0x81e800
- `clearweaponcargoglobal` unary 0x81e910
- `clientowner` nular 0x87c810
- `closedialog` unary 0x8ae4a0
- `commander` unary 0x509790
- `compatiblemagazines` unary 0x813e40
- `compile` unary 0x2e4f90
- `configclasses` unary 0x7f2540
- `configfile` nular 0x893030
- `configname` unary 0x7f0000
- `configof` unary 0x7f4e70
- `configsourcemod` unary 0x7f3780
- `connectterminaltouav` binary 0x466ca0
- `continue` nular 0x883ea0
- `copytoclipboard` unary 0x467d00
- `cos` unary 0x2c7e00
- `count` unary 0x2d92d0
- `createdialog` unary 0x8ae510
- `creategroup` unary 0x187db0
- `createhashmap` nular 0x7fcbc0
- `createhashmapfromarray` unary 0x7fcc40
- `createmarker` unary 0x82f150
- `createmarkerlocal` unary 0x82e7d0
- `createunit` binary 0x547680
- `createvehicle` unary 0x54aa60
- `createvehiclecrew` unary 0x46a0e0
- `createvehiclelocal` unary 0x54af50
- `crew` unary 0x519d00
- `ctrlcommit` binary 0x8b1f50
- `ctrlcreate` binary 0x8acc20
- `ctrldelete` unary 0x8ae390
- `ctrlposition` unary 0x8b28d0
- `ctrlsetbackgroundcolor` binary 0x8b4190
- `ctrlsetfade` binary 0x8b4650
- `ctrlsetfocus` unary 0x8b2110
- `ctrlsetposition` binary 0x8b6100
- `ctrlsetstructuredtext` binary 0x8b6c50
- `ctrlsettext` unary 0x8ade30
- `ctrlsettextcolor` binary 0x8b6ef0
- `ctrltext` unary 0x8b30d0
- `ctrltextheight` unary 0x8b9390
- `currentmagazine` unary 0x82d720
- `currentmuzzle` unary 0x46ac40
- `currentpilot` unary 0x50a4c0
- `currentweapon` unary 0x82ded0
- `currentzeroing` unary 0x46b420
- `cursorobject` nular 0x886d10
- `cursortarget` nular 0x886d70
- `customwaypointposition` nular 0x87cc10
- `damage` unary 0x50e340
- `date` nular 0x889c10
- `daytime` nular 0x886e10
- `default` unary 0x2ebcf0
- `deleteat` binary 0x2d9730
- `deletegroup` unary 0x188130
- `deletemarker` unary 0x82f4b0
- `deletemarkerlocal` unary 0x82f5c0
- `deletevehicle` unary 0x54b2f0
- `deletevehiclecrew` unary 0x46df90
- `deletewaypoint` unary 0x8d8a00
- `detach` unary 0x509d70
- `diag_deltatime` nular 0x887e00
- `diag_fps` nular 0x887e40
- `diag_log` unary 0x2c9aa0
- `diag_ticktime` nular 0x887f00
- `dialog` nular 0x897370
- `direction` unary 0x50e890
- `disableai` binary 0x509ec0
- `displayaddeventhandler` binary 0x8b7e50
- `displayctrl` unary 0x8aea50
- `displaynull` nular 0x8935d0
- `displayremoveeventhandler` binary 0x8b8b00
- `distance` binary 0x50a1b0
- `distance2d` binary 0x50a010
- `do` binary 0x2e57f0
- `drawicon3d` unary 0x5551f0
- `driver` unary 0x50a3b0
- `drop` unary 0xe91c00
- `east` nular 0x892a60
- `effectivecommander` unary 0x50a450
- `else` binary 0x2e5190
- `emptypositions` binary 0x50a530
- `enablecamshake` unary 0x7e9090
- `enablestamina` binary 0x877620
- `engineon` binary 0x54c180
- `everycontainer` unary 0x820580
- `exitwith` binary 0x2eb7d0
- `exp` unary 0x2caf90
- `eyepos` unary 0x5132b0
- `faction` unary 0x486460
- `false` nular 0x2c6430
- `find` binary 0x2d9da0
- `finddisplay` unary 0x8b9140
- `findemptyposition` binary 0x473c70
- `findif` binary 0x2da020
- `fire` binary 0x50b700
- `flag` unary 0x50f030
- `floor` unary 0x2cb410
- `flyinheight` binary 0x51f610
- `fog` nular 0x889ee0
- `for` unary 0x2eb400
- `forceadduniform` binary 0x81ec20
- `forceweatherchange` nular 0x888010
- `foreach` binary 0x2da570
- `forgettarget` binary 0x1c03b0
- `format` unary 0x53ed80
- `from` binary 0x2eb980
- `fuel` unary 0x50bdc0
- `fullcrew` unary 0x47c080
- `get` binary 0x7fe580
- `getallhitpointsdamage` unary 0x50be70
- `getanimspeedcoef` unary 0x8777b0
- `getarray` unary 0x7ef020
- `getassignedcuratorlogic` unary 0x808020
- `getattacktarget` unary 0x1c4570
- `getcameraviewdirection` unary 0x50e440
- `getconnecteduav` unary 0x482d70
- `getcustomaimcoef` unary 0x877810
- `getdir` unary 0x50e890
- `getfriend` binary 0x185db0
- `getmarkerpos` unary 0x82fa90
- `getmodelinfo` unary 0x5101c0
- `getnumber` unary 0x7f00f0
- `getobjectviewdistance` nular 0x88ac20
- `getordefault` binary 0x7fe7b0
- `getplayeruid` unary 0x4928c0
- `getpos` unary 0x512210
- `getposasl` unary 0x512410
- `getposaslvisual` unary 0x5172c0
- `getposatl` unary 0x5129b0
- `getrelpos` binary 0x513bf0
- `getsensorthreats` unary 0x1c27b0
- `getterrainheightasl` unary 0x497940
- `gettext` unary 0x7f03a0
- `getunitloadout` unary 0x822c20
- `getvariable` binary 0x505120
- `goggles` unary 0x823630
- `group` unary 0x18afa0
- `groups` unary 0x188630
- `grpnull` nular 0x88c760
- `gunner` unary 0x518830
- `handgunweapon` unary 0x820e30
- `hasinterface` nular 0x88c780
- `headgear` unary 0x823870
- `hint` unary 0x53c9d0
- `hmd` unary 0x823740
- `if` unary 0x2d29d0
- `image` unary 0x5467e0
- `in` binary 0x2dae40
- `inputaction` unary 0x4870f0
- `isclass` unary 0x7f06a0
- `isengineon` unary 0x54f1f0
- `isequalto` binary 0x487240
- `isequaltype` binary 0x4f9570
- `iskindof` binary 0x7f5ca0
- `ismultiplayer` nular 0x8905d0
- `isnil` unary 0x2d83b0
- `isnotequalto` binary 0x487270
- `isnull` unary 0x518ff0
- `isnumber` unary 0x7f07e0
- `isonroad` unary 0x529a50
- `isplayer` unary 0x519060
- `isserver` nular 0x8907e0
- `isstaminaenabled` unary 0x877a60
- `istouchingground` unary 0x519200
- `itemcargo` unary 0x823ba0
- `items` unary 0x81db10
- `join` binary 0x18ae40
- `joinsilent` binary 0x18ae20
- `joinstring` binary 0x2d8640
- `keyname` unary 0x487360
- `keys` unary 0x7ff1d0
- `knowsabout` binary 0x1c0720
- `land` binary 0x519860
- `leader` unary 0x18b020
- `lifestate` unary 0x50fb70
- `lightnings` nular 0x88aac0
- `lineintersectssurfaces` unary 0x4ffbf0
- `linkitem` binary 0x823bc0
- `list` unary 0x519c40
- `load` unary 0x81ec50
- `local` unary 0x518f40
- `locationposition` unary 0xce6ef0
- `lock` unary 0x16e600
- `locked` unary 0x51a670
- `log` unary 0x2cb010
- `magazines` unary 0x81ee70
- `magazinesallturrets` unary 0x821b90
- `magazinesammo` unary 0x81ef60
- `magazinesammocargo` unary 0x81f200
- `magazinesammofull` unary 0x81f3e0
- `mapgridposition` unary 0x502ed0
- `markertext` unary 0x8302f0
- `max` binary 0x2e9150
- `min` binary 0x2e91a0
- `missionname` nular 0x891b40
- `missionnamespace` nular 0x891ef0
- `mod` binary 0x2eb200
- `modeltoworld` binary 0x51aaa0
- `modeltoworldvisual` binary 0x51ab00
- `modparams` unary 0x48a310
- `move` binary 0x189480
- `moveinany` binary 0x5041d0
- `moveindriver` binary 0x51b350
- `moveout` unary 0x51b960
- `name` unary 0x51bb70
- `nearentities` binary 0x48a750
- `nearestlocations` unary 0xce8cd0
- `nearestobjects` unary 0x48d6d0
- `nearestterrainobjects` unary 0x48dee0
- `nearroads` binary 0x48c620
- `nil` nular 0x2eaa00
- `not` unary 0x2c6450
- `objectparent` unary 0x4904d0
- `objnull` nular 0x892040
- `opencuratorinterface` nular 0x80b320
- `openmap` unary 0x527b60
- `or` binary 0x2c64a0
- `overcast` nular 0x88ace0
- `owner` unary 0x511eb0
- `param` unary 0x4918b0
- `params` unary 0x4924a0
- `parsenumber` unary 0x2de9c0
- `parsetext` unary 0x546900
- `pixelh` nular 0x88ade0
- `pixelw` nular 0x88ae50
- `player` nular 0x892060
- `playsoundui` unary 0x529360
- `position` unary 0x5121f0
- `positioncameratoworld` unary 0x7ea9b0
- `ppeffectadjust` binary 0xb2d2f0
- `ppeffectcommit` binary 0xb2e8f0
- `ppeffectcreate` unary 0xb2eec0
- `ppeffectenable` binary 0xb2f460
- `primaryweapon` unary 0x822160
- `priority` unary 0xdeba80
- `private` unary 0x2e5570
- `profilenamespace` nular 0x891f50
- `publicvariable` unary 0x52aac0
- `pushback` binary 0x2db130
- `pushbackunique` binary 0x2db220
- `radiovolume` nular 0x88b990
- `rain` nular 0x88b9e0
- `rainbow` nular 0x88ba10
- `random` unary 0x2dee90
- `regexreplace` binary 0x8474e0
- `reload` unary 0x550df0
- `remotecontrol` binary 0x51c850
- `remoteexec` unary 0x8a15f0
- `remoteexeccall` unary 0x8a0990
- `removebackpackglobal` unary 0x82c3e0
- `removemagazinesturret` binary 0x826870
- `removemissioneventhandler` unary 0x17aa90
- `removeweapon` binary 0x826f20
- `resize` binary 0x2db340
- `resources` unary 0x18f410
- `reveal` binary 0x1c07d0
- `round` unary 0x2e0a30
- `safezoneh` nular 0x892520
- `safezonew` nular 0x892570
- `safezonex` nular 0x892610
- `safezoney` nular 0x8926b0
- `saveprofilenamespace` nular 0x8927f0
- `score` unary 0x514280
- `screentoworld` unary 0x7eb4d0
- `secondaryweapon` unary 0x822230
- `select` binary 0x2db9f0
- `selectrandom` unary 0x2dc050
- `set` binary 0x2dc640
- `setacctime` unary 0x531580
- `setammo` binary 0x535840
- `setanimspeedcoef` binary 0x877cb0
- `setbehaviour` binary 0x189a80
- `setcaptive` binary 0x51e700
- `setcombatmode` binary 0x189c90
- `setcurrentwaypoint` binary 0x8db1d0
- `setcustomaimcoef` binary 0x877db0
- `setdamage` binary 0x51e9e0
- `setdate` unary 0x5327a0
- `setdir` binary 0x51eed0
- `setdropinterval` binary 0xe92310
- `setfatigue` binary 0x51f1a0
- `setfog` binary 0x5338e0
- `setfuel` binary 0x51f9a0
- `sethitpointdamage` binary 0x5205c0
- `setlightambient` binary 0x4feae0
- `setlightbrightness` binary 0x4ff020
- `setlightcolor` binary 0x4ff0c0
- `setlightdaylight` binary 0x4ff460
- `setlightnings` binary 0x534e20
- `setmarkercolor` binary 0x830ba0
- `setmarkercolorlocal` binary 0x830f20
- `setmarkerdirlocal` binary 0x8313a0
- `setmarkersizelocal` binary 0x8324a0
- `setmarkertext` binary 0x832670
- `setmarkertextlocal` binary 0x8328d0
- `setmarkertype` binary 0x832a50
- `setmarkertypelocal` binary 0x832dd0
- `setmaxload` binary 0x8278a0
- `setmissiletarget` binary 0x535110
- `setobjecttextureglobal` binary 0x899620
- `setobjectviewdistance` unary 0x5364d0
- `setovercast` binary 0x536ba0
- `setparticlecircle` binary 0xe91fb0
- `setparticleparams` binary 0xe92470
- `setparticlerandom` binary 0xe92660
- `setpilotlight` binary 0x552ac0
- `setpos` binary 0x5214b0
- `setposasl` binary 0x5216e0
- `setposatl` binary 0x521a30
- `setrain` unary 0x538ba0
- `settimemultiplier` unary 0x53a340
- `setunconscious` binary 0x522fa0
- `setunitloadout` binary 0x827a00
- `setunitrecoilcoefficient` binary 0x53af80
- `setvariable` binary 0x5054e0
- `setvectordir` binary 0x5236b0
- `setvectordirandup` binary 0x523970
- `setvectorup` binary 0x523d30
- `setvehicleammo` binary 0x551eb0
- `setvelocity` binary 0x523fd0
- `setvelocitymodelspace` binary 0x524140
- `setviewdistance` unary 0x53b810
- `setwaypointloiterradius` binary 0x8dbbf0
- `setwaypointloitertype` binary 0x8dbde0
- `setwaypointtype` binary 0x8dce20
- `setweaponreloadingtime` binary 0x53bea0
- `showhud` unary 0x8b08a0
- `side` unary 0x524cb0
- `sidechat` binary 0x1957e0
- `sidelogic` nular 0x892b00
- `sideunknown` nular 0x892b20
- `sin` unary 0x2e3e90
- `size` unary 0xce7520
- `skill` binary 0x516070
- `sleep` unary 0x548e90
- `sort` binary 0x2dc830
- `spawn` binary 0x16e700
- `speed` unary 0x516230
- `splitstring` binary 0x2e3f70
- `sqrt` unary 0x2ddab0
- `step` binary 0x2eb9f0
- `stop` binary 0x524ee0
- `stopped` unary 0x524f70
- `str` unary 0x2c6020
- `surfacenormal` unary 0x540d00
- `switch` unary 0x2ebe40
- `switchcamera` unary 0x525260
- `switchlight` binary 0x5253b0
- `systemchat` unary 0x197600
- `systemtimeutc` nular 0x87a730
- `targets` binary 0x1bfdd0
- `terminate` unary 0x52e940
- `text` unary 0x546bf0
- `then` binary 0x2e5940
- `throw` unary 0x2ec080
- `time` nular 0x888070
- `to` binary 0x2eba60
- `tofixed` unary 0x476780
- `tolower` unary 0x2e4770
- `toupper` unary 0x2e4a60
- `true` nular 0x2c65d0
- `type` unary 0xce77c0
- `typeof` unary 0x516800
- `uavcontrol` unary 0x546eb0
- `uinamespace` nular 0x891fc0
- `uisleep` unary 0x546d80
- `unassigncurator` unary 0x80d5e0
- `uniform` unary 0x828050
- `uniformcontainer` unary 0x827de0
- `unitisuav` unary 0x5196f0
- `unitrecoilcoefficient` unary 0x49aab0
- `units` unary 0x18a7f0
- `unlinkitem` binary 0x828160
- `values` unary 0x7ff3f0
- `vectoradd` binary 0x8d5e30
- `vectorcos` binary 0x8d60a0
- `vectorcrossproduct` binary 0x8d6140
- `vectordiff` binary 0x8d71b0
- `vectordir` unary 0x516de0
- `vectordirvisual` unary 0x516e00
- `vectordistance` binary 0x8d6320
- `vectordotproduct` binary 0x8d6420
- `vectormagnitude` unary 0x8d6990
- `vectormultiply` binary 0x8d6b90
- `vectornormalized` unary 0x8d6f10
- `vectorup` unary 0x516e60
- `vehicle` unary 0x525a70
- `vehicles` nular 0x88c2e0
- `velocity` unary 0x516ea0
- `velocitymodelspace` unary 0x516fa0
- `vest` unary 0x8284a0
- `vestcontainer` unary 0x828180
- `viewdistance` nular 0x88c3c0
- `visiblemap` nular 0x890530
- `waituntil` unary 0x2e9090
- `waypoints` unary 0x188f90
- `weaponcargo` unary 0x8285b0
- `weapons` unary 0x81f410
- `weaponsitems` unary 0x81f430
- `weaponsitemscargo` unary 0x81f7e0
- `weaponsturret` binary 0x525b20
- `west` nular 0x892a20
- `while` unary 0x2eac50
- `wind` nular 0x88c470
- `with` unary 0x2dd140
- `worldname` nular 0x88c6f0
- `worldsize` nular 0x88c710

## External dependencies by mod
### ACE
ace_advanced_fatigue(1), ace_advanced_fatigue_ae1Reserve(1), ace_advanced_fatigue_ae2Reserve(1), ace_advanced_fatigue_anFatigue(1), ace_advanced_fatigue_anReserve(1), ace_advanced_fatigue_muscleDamage(1), ace_arsenal(1), ace_arsenal_fnc_initBox(1), ace_arsenal_fnc_openBox(1), ace_cargo_fnc_paradropItem(1), ace_cargo_fnc_setSize(1), ace_cargo_loaded(1), ace_medical(1), ace_medical_bloodVolume(1), ace_medical_treatment(1), ace_medical_treatment_fnc_fullHealLocal(1), ace_medical_woundReceived(1), ace_nightvision_(1), ace_nightvision_aimDownSightsBlur(1), ace_nightvision_fnc_refreshGoggleType(1), ace_nightvision_fogScaling(1), ace_nightvision_nextEffectsUpdate(1), ace_nightvision_noiseScaling(1), ace_nightvision_nvgBlend(1), ace_nightvision_nvgBlurRadius(1), ace_nightvision_nvgColorize(1), ace_nightvision_nvgGeneration(1), ace_nightvision_nvgOffset(1), ace_nightvision_nvgWeight(1)

### Antistasi
A3A_fnc_AIVehInit(1), A3A_fnc_addAggression(1), A3A_fnc_buildHQ(1), A3A_fnc_citySupportChange(1), A3A_fnc_cityinfo(1), A3A_fnc_commsMP(1), A3A_fnc_createSDKGarrisonsTemp(1), A3A_fnc_empty(1), A3A_fnc_garrisonUpdate(1), A3A_fnc_goUndercover(1), A3A_fnc_markerChange(1), A3A_fnc_missionRequest(1), A3A_fnc_moveHQ(1), A3A_fnc_resourcesFIA(2), A3A_fnc_resourcesPlayer(1), A3A_fnc_singleAttack(1), A3A_fnc_tierCheck(1), A3A_fnc_unlockEquipment(1), A3A_fnc_updatePreference(1), JN_fnc_arsenal_handleAction(1), jn_fnc_arsenal_addItem(1), jn_fnc_arsenal_itemType(1), jn_fnc_arsenal_removeItem(1)

### CBA
CBA_fnc_addEventHandler(1), CBA_fnc_addKeybind(1), CBA_fnc_setStatusEffect(4), CBA_fnc_writeValue(1)

### TFAR
TFAR_fnc_onLRTangentPressed(1), TFAR_fnc_onLRTangentReleased(1), TFAR_fnc_onSwTangentPressed(1), TFAR_fnc_onSwTangentReleased(1)

### other
Kravitch_fnc_openMenu(1)

### vanilla (BIS_fnc)
BIS_fnc_arsenal(2), BIS_fnc_basicBackpack(1), BIS_fnc_camera(1), BIS_fnc_colorRGBtoHTML(1), BIS_fnc_compatibleItems(1), BIS_fnc_fire(1), BIS_fnc_itemType(1), BIS_fnc_nearestPosition(2), BIS_fnc_secondsToString(1), BIS_fnc_serialize(1), BIS_fnc_sortBy(2), BIS_fnc_taskCompleted(1), BIS_fnc_taskDescription(1), BIS_fnc_taskDestination(1), BIS_fnc_taskSetCurrent(1), BIS_fnc_tasksUnit(1), BIS_fnc_timeToString(2), bis_fnc_addStackEventHandler(1)

## Variables written (the compatibility protocol)
A3A_reported, ACE_GForceCoef, Addons, HALs_store_trader_sale, HMN_autoload, HMN_bindList, HMN_cmBusy, HMN_cmEH, HMN_counted, HMN_credited, HMN_dismissed, HMN_favs, HMN_genuine, HMN_jnaFresh, HMN_kind, HMN_loadoutPresets, HMN_looted, HMN_profileSlot, HMN_server, HMN_spawned, HMN_sqfStateBase, HMN_sqfVal, HMN_stats, incapacitated, owner, tf_receivingDistanceMultiplicator, tf_sendingDistanceMultiplicator

# Per file
## core\fn_children.sqf

- commands (14): call, false, get, getordefault, if, in, isequaltype, list, params, private, select, set, then, true


## core\fn_close.sqf

- commands (2): call, false


## core\fn_init.sqf

- commands (55): addeventhandler, addmissioneventhandler, ammo, and, call, compile, configfile, createhashmap, createhashmapfromarray, ctrlsetbackgroundcolor, default, diag_ticktime, displayaddeventhandler, else, exitwith, false, finddisplay, foreach, format, get, getnumber, getplayeruid, getvariable, hasinterface, if, in, isclass, isequalto, ismultiplayer, isnil, isnull, isserver, keys, load, lock, locked, missionnamespace, objnull, or, params, player, private, profilenamespace, rainbow, select, set, setvariable, sin, size, spawn, speed, then, to, true, waituntil

- setVariable: HMN_server

- getVariable: HMN_autoload

- external fns: A3A_fnc_resourcesFIA, CBA_fnc_addKeybind, ace_advanced_fatigue, ace_arsenal, ace_medical

- event handlers: Draw3D, EachFrame, FiredMan, KeyDown, Reloaded


## core\fn_navigate.sqf

- commands (35): action, call, case, count, deleteat, do, else, exitwith, for, format, from, get, getordefault, if, in, isequalto, isnil, isnotequalto, list, max, min, name, nil, params, parsenumber, private, pushback, select, set, step, switch, then, to, tofixed, type


## core\fn_node.sqf

- commands (22): action, case, createhashmapfromarray, default, do, false, get, getordefault, in, list, max, min, name, or, params, private, select, set, step, switch, text, type


## core\fn_notify.sqf

- commands (40): call, ctrlcommit, ctrlcreate, ctrldelete, ctrlposition, ctrlsetbackgroundcolor, ctrlsetfade, ctrlsetposition, ctrlsetstructuredtext, ctrltextheight, else, false, find, finddisplay, for, foreach, format, if, in, isnull, max, params, parsetext, pixelh, pixelw, private, pushback, regexreplace, safezoneh, safezonex, safezoney, select, set, size, spawn, text, then, true, uisleep, waituntil


## core\fn_onkeydown.sqf

- commands (20): call, case, default, do, else, exitwith, false, for, if, in, isnil, keys, params, private, switch, then, to, true, while, with


## core\fn_open.sqf

- commands (10): admin, call, exitwith, for, if, in, locked, name, or, true


## core\fn_presence.sqf

- commands (14): allusers, and, count, do, exitwith, false, if, in, ismultiplayer, local, locked, or, true, with


## core\fn_profile.sqf

- commands (34): and, apply, call, case, count, createhashmap, default, do, exitwith, false, format, get, getordefault, getvariable, if, in, isnotequalto, load, locked, missionnamespace, name, param, params, private, profilenamespace, saveprofilenamespace, select, set, setvariable, switch, then, to, type, with

- getVariable: HMN_profileSlot, HMN_profileSlotNames


## core\fn_prompt.sqf

- commands (22): call, closedialog, createdialog, ctrlsetbackgroundcolor, ctrlsetfocus, ctrlsettext, ctrltext, default, displayaddeventhandler, displayctrl, displaynull, exitwith, false, getvariable, if, in, params, private, text, to, true, uinamespace

- getVariable: HMN_promptDisplay

- event handlers: KeyDown


## core\fn_pushlist.sqf

- commands (10): call, count, for, if, list, min, params, private, pushback, select


## core\fn_render.sqf

- commands (61): and, apply, call, case, continue, count, ctrlcommit, ctrlcreate, ctrldelete, ctrlposition, ctrlsetbackgroundcolor, ctrlsetposition, ctrlsetstructuredtext, ctrlsettext, ctrlsettextcolor, ctrltextheight, default, do, else, exitwith, false, finddisplay, for, foreach, format, from, get, getordefault, if, in, isequalto, isnotequalto, isnull, joinstring, list, max, min, name, params, parsetext, pixelh, pixelw, private, pushback, regexreplace, safezoneh, safezonew, safezonex, safezoney, select, set, size, switch, text, then, to, tofixed, true, type, units, with

- external fns: BIS_fnc_colorRGBtoHTML


## core\fn_settask.sqf

- commands (12): deleteat, else, if, isnil, nil, or, params, private, select, set, then, to


## core\fn_sound.sqf

- commands (5): get, if, playsoundui, then, true


## core\fn_stack.sqf

- commands (9): for, get, if, in, name, params, private, set, then


## core\fn_theme.sqf

- commands (7): case, default, do, get, params, switch, text


## core\fn_walk.sqf

- commands (11): call, foreach, get, getordefault, if, in, isequaltype, name, params, private, then


## core\hamon_engine_boot.sqf

- commands (73): acos, action, addeventhandler, agltoasl, aimpos, alive, and, apply, call, case, continue, damage, default, direction, do, driver, else, exitwith, eyepos, false, find, finddisplay, floor, for, foreach, from, get, getposasl, getvariable, if, in, isnil, isnull, keys, max, min, missionnamespace, mod, moveout, nearentities, objectparent, objnull, or, param, params, player, position, private, screentoworld, select, set, setdamage, setposasl, setvariable, setvectordir, setvelocity, side, spawn, str, switch, systemchat, then, time, to, true, vectoradd, vectorcos, vectordiff, vectormagnitude, vectormultiply, velocity, waituntil, with

- setVariable: HMN_sqfStateBase, HMN_sqfVal

- getVariable: HMN_sqfStateBase

- external fns: BIS_fnc_serialize, CBA_fnc_writeValue, bis_fnc_addStackEventHandler

- event handlers: FiredMan


## tabs\fn_a3aarmsdealer.sqf

- commands (42): action, and, apply, call, configfile, count, createhashmap, distance2d, else, exitwith, false, for, format, from, get, getrelpos, gettext, getvariable, if, isclass, isnil, isnull, keys, list, missionnamespace, not, objnull, or, params, player, private, select, setvariable, sort, text, then, to, tofixed, true, vehicle, vehicles, while

- setVariable: HALs_store_trader_sale

- getVariable: A3U_blackMarketStock, HALs_store_trader_sale, HMN_savedDealerSale, blackMarketIgnoreRequirements, traderX


## tabs\fn_a3abestloadout.sqf

- commands (115): abs, action, addbackpackglobal, addhandgunitem, addheadgear, additem, addmagazine, addprimaryweaponitem, addsecondaryweaponitem, addvest, addweapon, ammo, and, apply, assigneditems, backpack, backpackcontainer, backpacks, binocular, call, canadd, case, clearallitemsfrombackpack, clearbackpackcargoglobal, clearitemcargoglobal, clearmagazinecargoglobal, clearweaponcargoglobal, clientowner, compatiblemagazines, configclasses, configfile, count, createhashmap, createhashmapfromarray, damage, default, diag_ticktime, distance, do, else, exitwith, faction, false, find, findif, for, forceadduniform, foreach, format, from, get, getarray, getnumber, getordefault, gettext, getvariable, gunner, handgunweapon, headgear, if, in, isclass, isequalto, isequaltype, isnil, isnotequalto, isnull, isnumber, isserver, itemcargo, items, leader, linkitem, list, load, lock, magazines, magazinesammofull, max, min, missionnamespace, nil, or, params, player, primaryweapon, private, pushback, remoteexec, removebackpackglobal, removeweapon, score, secondaryweapon, select, set, setvariable, size, spawn, sqrt, switch, then, to, tolower, true, uniform, uniformcontainer, unlinkitem, velocity, vest, vestcontainer, waituntil, weaponcargo, weapons, weaponsitems, with

- setVariable: HMN_jnaFresh

- getVariable: jna_dataList

- external fns: BIS_fnc_compatibleItems, BIS_fnc_itemType, ace_medical_treatment, jn_fnc_arsenal_addItem, jn_fnc_arsenal_itemType, jn_fnc_arsenal_removeItem


## tabs\fn_a3acontrol.sqf

- commands (59): action, and, apply, call, clientowner, commander, configfile, createhashmapfromarray, cursorobject, distance2d, exitwith, faction, false, findemptyposition, for, format, from, get, getmarkerpos, gettext, getvariable, group, if, in, isclass, isequalto, iskindof, isnull, leader, list, log, max, min, missionnamespace, move, name, params, player, position, private, publicvariable, random, remoteexec, remoteexeccall, select, set, setposatl, sideunknown, skill, sleep, spawn, step, then, time, to, type, typeof, vehicle, vehicles

- getVariable: skillFIA

- external fns: A3A_fnc_buildHQ, A3A_fnc_citySupportChange, A3A_fnc_missionRequest, A3A_fnc_moveHQ, A3A_fnc_singleAttack, BIS_fnc_nearestPosition


## tabs\fn_buildtree.sqf

- commands (23): and, call, createhashmap, exitwith, find, get, getordefault, if, in, isequalto, joinstring, list, locked, or, params, private, select, set, then, true, type, while, with


## tabs\fn_gamefairplay.sqf

- commands (129): abs, action, addeventhandler, addmissioneventhandler, alive, ammo, and, apply, asltoagl, call, camcommit, camcreate, camdestroy, cameraeffect, camsetpos, camsettarget, case, ceil, civilian, configfile, cos, count, createhashmap, createhashmapfromarray, ctrlcommit, ctrlcreate, ctrldelete, ctrlsetbackgroundcolor, ctrlsetposition, currentmagazine, currentweapon, currentzeroing, damage, default, diag_deltatime, diag_ticktime, distance, do, drawicon3d, else, exitwith, false, finddisplay, findif, floor, for, foreach, format, from, get, getfriend, getnumber, getordefault, getposasl, getposaslvisual, gettext, getvariable, group, if, in, isequalto, isequaltype, iskindof, isnil, isnotequalto, isnull, joinstring, lifestate, list, lock, mapgridposition, max, min, missionname, missionnamespace, modeltoworld, name, nil, not, objnull, or, params, parsenumber, player, playsoundui, position, ppeffectadjust, ppeffectcommit, ppeffectcreate, ppeffectenable, private, profilenamespace, pushback, round, safezoneh, safezonew, safezonex, safezoney, saveprofilenamespace, select, set, setvariable, showhud, side, sin, speed, splitstring, sqrt, step, str, switch, terminate, text, then, throw, time, to, tofixed, toupper, true, type, vectoradd, vehicle, velocity, weapons, while, wind, with, worldname

- setVariable: HMN_counted, HMN_credited, HMN_kind, HMN_stats

- getVariable: ACE_isUnconscious, HMN_counted, HMN_credited, HMN_kind, HMN_lastTaken, HMN_letterbox, HMN_stats, campaignID, incapacitated

- external fns: CBA_fnc_addEventHandler, ace_medical_woundReceived

- event handlers: Dammaged, Ended, EntityKilled, HitPart, Killed, MPEnded


## tabs\fn_gameradiomusic.sqf

- commands (50): action, and, backpack, call, count, createhashmapfromarray, diag_log, do, else, exitwith, false, floor, foreach, format, from, get, getvariable, if, in, isequalto, ismultiplayer, keys, list, log, max, min, missionnamespace, or, params, player, private, pushback, radiovolume, random, remoteexec, select, set, side, sidechat, sleep, spawn, step, stop, stopped, then, time, to, true, while, with

- getVariable: TF_tangent_lr_pressed, TF_tangent_sw_pressed

- external fns: BIS_fnc_secondsToString, TFAR_fnc_onLRTangentPressed, TFAR_fnc_onLRTangentReleased, TFAR_fnc_onSwTangentPressed, TFAR_fnc_onSwTangentReleased


## tabs\fn_hamongenuine.sqf

- commands (72): action, admin, ammo, and, apply, backpack, call, count, createhashmapfromarray, default, deleteat, distance, do, else, exitwith, faction, false, find, fire, floor, for, foreach, format, from, fuel, get, getordefault, getvariable, if, image, in, isequalto, isnil, isnotequalto, list, lock, locked, max, min, move, name, not, or, param, params, private, profilenamespace, pushbackunique, reload, resources, round, saveprofilenamespace, select, set, setvariable, spawn, speed, switch, systemtimeutc, text, then, time, to, tolower, toupper, true, type, vehicle, vehicles, weapons, while, with

- setVariable: HMN_genuine

- getVariable: HMN_genuine

- external fns: Kravitch_fnc_openMenu


## tabs\fn_selfaim.sqf

- commands (77): acctime, acos, agltoasl, aimpos, alive, and, asltoagl, call, cameraon, cameraview, checkvisibility, count, createhashmap, createhashmapfromarray, deleteat, diag_ticktime, dialog, direction, drawicon3d, else, exitwith, eyepos, false, fire, for, foreach, from, get, getdir, getposasl, gunner, if, in, inputaction, isequalto, ismultiplayer, isnull, list, max, min, mod, move, nearentities, nil, objectparent, objnull, or, params, player, position, positioncameratoworld, private, round, select, set, setacctime, setdir, setvectordir, setvelocity, speed, step, targets, then, time, to, true, vectoradd, vectorcos, vectordiff, vectordistance, vectormagnitude, vectormultiply, vectornormalized, velocity, visiblemap, while, with


## tabs\fn_selfloot.sqf

- commands (82): action, addbackpack, additemcargoglobal, addmagazinecargoglobal, alive, ammo, and, apply, backpack, backpackcontainer, backpacks, call, clearbackpackcargoglobal, clearitemcargoglobal, clearmagazinecargoglobal, clearweaponcargoglobal, compatiblemagazines, configof, createhashmapfromarray, createmarkerlocal, createvehicle, daytime, deletemarkerlocal, diag_ticktime, else, exitwith, faction, false, for, foreach, format, from, get, getposatl, getrelpos, gettext, getunitloadout, getvariable, goggles, handgunweapon, headgear, if, in, isequalto, isnil, isnotequalto, isnull, items, list, load, magazines, max, min, objnull, or, params, player, position, primaryweapon, private, profilenamespace, saveprofilenamespace, secondaryweapon, select, set, setmarkercolorlocal, setmarkertextlocal, setmarkertypelocal, setunitloadout, setvariable, size, sleep, spawn, step, then, to, true, type, vehicle, vehicles, weapons, with

- setVariable: HMN_loadoutPresets

- getVariable: HMN_loadoutPresets

- external fns: A3A_fnc_empty, BIS_fnc_arsenal, BIS_fnc_timeToString, ace_arsenal_fnc_initBox, ace_cargo_fnc_setSize


## tabs\fn_selfnightvision.sqf

- commands (33): action, and, apply, call, else, exitwith, false, fog, for, from, goggles, hmd, if, image, in, isequalto, isnil, isnotequalto, linkitem, list, nil, or, params, player, private, select, then, to, true, unlinkitem, values, while, with

- external fns: ace_nightvision_, ace_nightvision_aimDownSightsBlur, ace_nightvision_fnc_refreshGoggleType, ace_nightvision_fogScaling, ace_nightvision_nextEffectsUpdate, ace_nightvision_noiseScaling, ace_nightvision_nvgBlend, ace_nightvision_nvgBlurRadius, ace_nightvision_nvgColorize, ace_nightvision_nvgGeneration, ace_nightvision_nvgOffset, ace_nightvision_nvgWeight


## tabs\fn_selfsquad.sqf

- commands (70): action, agltoasl, alive, ammo, and, apply, call, case, civilian, commander, count, creategroup, createunit, cursortarget, default, diag_ticktime, distance, do, east, effectivecommander, exitwith, false, for, foreach, format, getrelpos, group, grpnull, gunner, if, in, isequalto, iskindof, isnil, isnull, isplayer, join, leader, list, local, name, nearentities, nil, not, objectparent, objnull, or, params, player, private, pushback, random, remotecontrol, remoteexec, remoteexeccall, select, setposasl, setvehicleammo, side, spawn, switch, switchcamera, then, to, true, units, vehicle, west, while, with

- external fns: BIS_fnc_sortBy, CBA_fnc_setStatusEffect


## tabs\fn_selfstealth.sqf

- commands (36): and, assignedtarget, call, count, deleteat, diag_ticktime, effectivecommander, exitwith, findif, fire, for, foreach, forgettarget, format, getattacktarget, goggles, group, groups, if, in, isnotequalto, knowsabout, leader, list, nearentities, or, params, player, private, pushbackunique, remoteexeccall, select, set, then, units, vehicle


## tabs\fn_selfteam.sqf

- commands (67): action, alive, allplayers, and, apply, arrayintersect, call, count, createmarker, deletemarker, diag_ticktime, direction, distance, distance2d, exitwith, false, for, foreach, format, from, get, getdir, getplayeruid, getpos, group, if, in, isequalto, iskindof, isnotequalto, isnull, isplayer, list, mapgridposition, name, not, objectparent, or, params, player, private, pushback, random, remoteexec, remoteexeccall, round, screentoworld, select, set, setmarkercolor, setmarkertext, setmarkertype, setposatl, setunconscious, setunitloadout, setvariable, side, sidechat, sleep, spawn, text, then, to, true, units, while, with

- setVariable: incapacitated


## tabs\fn_tabantistasi.sqf

- commands (86): action, and, apply, call, captive, civilian, configfile, count, createhashmap, crew, diag_ticktime, distance, distance2d, else, exitwith, faction, false, flag, for, foreach, format, from, get, getmarkerpos, getordefault, getpos, getposatl, getrelpos, getunitloadout, getvariable, gunner, if, in, isclass, isequalto, isequaltype, iskindof, isnil, isnull, isonroad, isplayer, items, leader, list, markertext, max, min, missionnamespace, name, nearroads, not, objectparent, objnull, openmap, or, param, params, player, position, private, publicvariable, pushback, pushbackunique, random, remoteexec, remoteexeccall, resources, round, select, set, setcaptive, setvariable, side, sideunknown, spawn, str, text, then, time, to, tofixed, true, typeof, vehicle, while, with

- setVariable: A3A_reported

- getVariable: A3A_faction_, A3A_reported, HMN_ucAdded, aggressionInvaders, aggressionOccupants, hr, moneyX, resourcesFIA, tierWar

- external fns: A3A_fnc_addAggression, A3A_fnc_cityinfo, A3A_fnc_createSDKGarrisonsTemp, A3A_fnc_garrisonUpdate, A3A_fnc_goUndercover, A3A_fnc_markerChange, A3A_fnc_resourcesFIA, A3A_fnc_resourcesPlayer, A3A_fnc_tierCheck, A3A_fnc_unlockEquipment, BIS_fnc_nearestPosition, BIS_fnc_sortBy, BIS_fnc_taskCompleted, BIS_fnc_taskDescription, BIS_fnc_taskDestination, BIS_fnc_taskSetCurrent, BIS_fnc_tasksUnit


## tabs\fn_tabfavourites.sqf

- commands (50): action, and, apply, call, case, count, createhashmap, createhashmapfromarray, default, deleteat, do, else, exitwith, false, fire, for, foreach, format, from, get, getordefault, getvariable, if, in, isequalto, keyname, keys, list, locked, name, nil, or, params, private, profilenamespace, pushback, regexreplace, saveprofilenamespace, select, set, setvariable, step, switch, then, to, true, type, weapons, while, with

- setVariable: HMN_bindList, HMN_favs

- getVariable: HMN_bindList, HMN_favs


## tabs\fn_tabgame.sqf

- commands (62): action, and, call, createdialog, ctrlcommit, ctrlcreate, ctrldelete, ctrlsetbackgroundcolor, ctrlsetposition, ctrlsetstructuredtext, daytime, diag_fps, diag_ticktime, distance, exitwith, finddisplay, format, getassignedcuratorlogic, getdir, getobjectviewdistance, getvariable, if, in, isnil, isnull, list, mapgridposition, max, min, missionnamespace, nil, opencuratorinterface, params, parsetext, pixelh, pixelw, player, position, private, remoteexec, round, safezoneh, safezonew, safezonex, safezoney, select, setobjectviewdistance, setvariable, setviewdistance, size, spawn, speed, step, then, time, to, true, units, vehicle, viewdistance, waituntil, with

- setVariable: tf_receivingDistanceMultiplicator, tf_sendingDistanceMultiplicator

- getVariable: TF_terrain_interception_coefficient

- external fns: BIS_fnc_camera, BIS_fnc_timeToString


## tabs\fn_tabhamon.sqf

- commands (49): action, admin, and, apply, call, count, createhashmap, default, deleteat, exitwith, false, find, for, format, from, get, getordefault, getvariable, if, in, ismultiplayer, keys, list, load, max, min, missionnamespace, name, or, params, position, private, profilenamespace, pushback, rainbow, saveprofilenamespace, select, set, setvariable, side, step, text, then, to, tolower, true, type, while, with

- setVariable: HMN_autoload, HMN_profileSlot

- getVariable: HMN_autoload, HMN_presenceInfo, HMN_profileSlot


## tabs\fn_tabself.sqf

- commands (125): action, addeventhandler, addmagazines, agltoasl, alive, ammo, and, apply, call, captive, configfile, count, createunit, createvehicle, crew, currentmagazine, currentmuzzle, damage, deleteat, deletevehicle, diag_deltatime, diag_ticktime, direction, do, drop, else, enablecamshake, enablestamina, exitwith, faction, false, findif, fire, for, foreach, format, from, get, getanimspeedcoef, getarray, getcameraviewdirection, getcustomaimcoef, getnumber, getposasl, getposatl, getrelpos, getterrainheightasl, gettext, getunitloadout, getvariable, group, handgunweapon, if, in, inputaction, isequalto, isequaltype, iskindof, isnil, isnotequalto, isnull, isplayer, isstaminaenabled, items, keys, land, list, magazines, max, min, missionnamespace, mod, move, nil, not, objectparent, or, params, player, primaryweapon, private, pushback, random, reload, remoteexeccall, secondaryweapon, select, set, setammo, setanimspeedcoef, setcaptive, setcustomaimcoef, setdamage, setfatigue, setposasl, setunitloadout, setunitrecoilcoefficient, setvariable, setvectordir, setvehicleammo, setvelocity, setweaponreloadingtime, spawn, speed, step, targets, then, to, true, type, typeof, uniform, unitrecoilcoefficient, units, vectoradd, vectorcrossproduct, vectormagnitude, vectormultiply, vectornormalized, vehicle, vehicles, velocity, weapons, while, with

- setVariable: ACE_GForceCoef

- getVariable: ACE_GForceCoef, ACE_isUnconscious, HMN_vehAmmoNext, WBK_DeathAnimMod_Flinch_PLR, ace_medical_bloodVolume

- external fns: BIS_fnc_arsenal, CBA_fnc_setStatusEffect, JN_fnc_arsenal_handleAction, ace_advanced_fatigue_ae1Reserve, ace_advanced_fatigue_ae2Reserve, ace_advanced_fatigue_anFatigue, ace_advanced_fatigue_anReserve, ace_advanced_fatigue_muscleDamage, ace_arsenal_fnc_openBox, ace_medical_bloodVolume

- event handlers: Deleted, HitPart


## tabs\fn_tabvehicle.sqf

- commands (134): action, addeventhandler, agltoasl, alive, allturrets, ammo, and, apply, asltoagl, break, call, clearbackpackcargoglobal, clearitemcargoglobal, clearmagazinecargoglobal, clearweaponcargoglobal, configfile, configof, createmarkerlocal, crew, cursorobject, damage, deleteat, deletemarkerlocal, deletevehicle, diag_deltatime, diag_ticktime, distance, do, drawicon3d, driver, else, emptypositions, engineon, exitwith, faction, false, find, findif, fire, for, foreach, format, from, fuel, fullcrew, get, getallhitpointsdamage, getdir, getposaslvisual, getposatl, getrelpos, getsensorthreats, gettext, getvariable, if, in, inputaction, isengineon, isequalto, iskindof, isnotequalto, isnull, isplayer, isserver, land, list, local, lock, locked, magazines, max, min, missionnamespace, mod, moveinany, moveindriver, moveout, name, nearestobjects, nil, objectparent, objnull, or, owner, param, params, player, playsoundui, private, pushback, pushbackunique, reload, remoteexec, remoteexeccall, round, select, set, setdamage, setfuel, setmarkercolorlocal, setmarkerdirlocal, setmarkertextlocal, setmarkertypelocal, setmaxload, setmissiletarget, setposasl, setposatl, setvariable, setvectorup, setvehicleammo, setvelocity, setvelocitymodelspace, setweaponreloadingtime, sleep, sort, spawn, speed, step, surfacenormal, then, time, to, tolower, true, type, vectoradd, vehicle, vehicles, velocity, velocitymodelspace, weapons, weaponsturret, while, with

- setVariable: HMN_cmBusy, HMN_cmEH

- getVariable: HMN_cmBusy, HMN_cmEH, HMN_godVehicles, HMN_hiddenVehicles, HMN_lastVehicle, HMN_savedVehicle, HMN_vehMarkers

- external fns: BIS_fnc_fire, CBA_fnc_setStatusEffect

- event handlers: IncomingMissile


## tabs\fn_tabworld.sqf

- commands (96): action, aimpos, alive, allplayers, ammo, and, apply, asltoagl, call, case, civilian, count, createhashmapfromarray, customwaypointposition, damage, date, default, deletevehicle, diag_ticktime, distance, distance2d, do, drawicon3d, drop, east, effectivecommander, else, exitwith, false, findif, fire, fog, for, foreach, format, from, fullcrew, get, getposasl, getrelpos, group, if, in, isequalto, iskindof, ismultiplayer, isnil, isnull, isplayer, list, locationposition, max, min, modeltoworldvisual, move, moveinany, moveout, name, nearentities, nearestlocations, nil, not, objectparent, or, overcast, params, player, position, priority, private, rain, random, remoteexec, resize, round, select, set, setacctime, setdamage, setdate, settimemultiplier, side, sort, speed, step, switch, text, then, time, to, true, units, vehicle, west, with, worldsize


## tabs\fn_vehicleextras.sqf

- commands (67): action, and, animatesource, animationsourcephase, apply, attachedto, attachto, call, configclasses, configname, configof, count, createvehicle, detach, diag_ticktime, exitwith, false, for, foreach, format, from, get, getarray, getpos, getposatl, gettext, getvariable, if, in, isequalto, iskindof, isnil, isnotequalto, isnull, items, land, list, local, or, params, player, position, private, remoteexec, remoteexeccall, round, select, set, setobjecttextureglobal, setposatl, setvectorup, setvelocity, side, sleep, spawn, speed, stop, surfacenormal, text, then, to, true, vectoradd, vectorup, vehicle, waituntil, while

- getVariable: Cargo, ace_cargo_loaded

- external fns: ace_cargo_fnc_paradropItem, ace_cargo_loaded


## tabs\fn_vehiclemouseaim.sqf

- commands (92): acos, alive, and, asin, asltoagl, atan2, boundingboxreal, call, camcommit, camcreate, camdestroy, cameraeffect, camsetfov, configof, cos, currentpilot, default, diag_deltatime, direction, displayaddeventhandler, displayremoveeventhandler, distance, drawicon3d, driver, else, exitwith, exp, false, find, finddisplay, for, format, from, get, getconnecteduav, getdir, getnumber, getposasl, getposaslvisual, getposatl, getterrainheightasl, if, in, inputaction, iskindof, isnull, istouchingground, keys, list, local, lock, max, min, missionnamespace, mod, nil, not, objectparent, objnull, or, params, player, private, round, select, set, setposasl, setvariable, setvectordirandup, setvelocity, sin, speed, step, terminate, then, to, true, uavcontrol, vectoradd, vectorcrossproduct, vectordir, vectordirvisual, vectordotproduct, vectormagnitude, vectormultiply, vectornormalized, vehicle, velocity, visiblemap, weapons, while, with

- event handlers: MouseMoving


## tabs\fn_worldairsupport.sqf

- commands (77): action, addwaypoint, alive, allowdamage, ammo, and, assigneditems, call, configfile, connectterminaltouav, count, createhashmapfromarray, createvehicle, createvehiclecrew, crew, deletevehicle, deletevehiclecrew, diag_ticktime, distance2d, driver, effectivecommander, exitwith, false, find, flyinheight, for, foreach, from, get, gettext, getvariable, group, gunner, if, isequalto, iskindof, isnull, linkitem, list, magazinesallturrets, max, min, missionnamespace, move, objnull, param, params, player, position, private, random, remotecontrol, remoteexeccall, removemagazinesturret, select, set, setcurrentwaypoint, setvariable, setwaypointloiterradius, setwaypointloitertype, setwaypointtype, side, sleep, spawn, step, switchcamera, then, time, to, tolower, true, type, unlinkitem, vehicles, weapons, while, with

- setVariable: HMN_dismissed

- getVariable: HMN_strikeDrone


## tabs\fn_worldcleanup.sqf

- commands (22): action, alldead, alldeadmen, call, count, deletevehicle, distance, find, foreach, format, get, list, max, min, nearestobjects, params, player, private, select, step, true, vehicles


## tabs\fn_worldesp.sqf

- commands (69): alive, alldeadmen, allmines, allunits, and, apply, asltoagl, call, case, civilian, configof, count, createhashmapfromarray, createmarkerlocal, crew, default, deletemarkerlocal, diag_ticktime, distance, distance2d, do, drawicon3d, exitwith, false, findif, for, foreach, format, from, get, getdir, getposasl, getposatl, gettext, group, if, in, isequalto, iskindof, isnull, list, local, max, min, nearestobjects, nil, or, params, player, private, pushback, round, select, set, setmarkercolorlocal, setmarkerdirlocal, setmarkersizelocal, setmarkertextlocal, setmarkertypelocal, side, step, switch, then, to, true, units, vectoradd, vehicles, with


## tabs\fn_worldsuperweapons.sqf

- commands (21): action, and, call, damage, for, format, from, get, in, land, list, name, params, private, then, to, tolower, units, vehicle, vehicles, with


## tabs\fn_worldtarget.sqf

- commands (52): action, agltoasl, and, call, configof, copytoclipboard, crew, cursorobject, cursortarget, deletevehicle, deletevehiclecrew, distance, else, exitwith, false, findif, for, foreach, format, get, getmodelinfo, getposasl, getrelpos, gettext, if, iskindof, isnull, isplayer, list, name, not, objectparent, objnull, or, params, player, private, remoteexeccall, round, select, setdamage, setfuel, setposasl, setvehicleammo, then, to, true, typeof, units, vectoradd, vehicles, with


## util\fn_airsupport.sqf

- commands (74): addwaypoint, alive, allowdamage, and, call, count, creategroup, createvehicle, createvehiclecrew, crew, deletegroup, deletevehicle, deletewaypoint, distance, distance2d, do, effectivecommander, else, faction, false, find, findif, flyinheight, for, foreach, format, from, get, getpos, getposatl, getvariable, group, if, in, iskindof, isnotequalto, isnull, join, joinsilent, local, move, nearentities, or, params, player, private, pushback, random, reveal, select, selectrandom, set, setbehaviour, setcombatmode, setcurrentwaypoint, setposatl, setvectordirandup, setvelocity, setwaypointloiterradius, setwaypointloitertype, setwaypointtype, side, sleep, spawn, step, then, time, to, true, vectoradd, vectormultiply, velocity, waypoints, while

- getVariable: HMN_dismissed


## util\fn_artillery.sqf

- commands (27): ammo, and, call, configfile, createvehicle, damage, do, for, format, from, get, getpos, gettext, mapgridposition, params, position, private, random, select, set, setposatl, setvectordirandup, setvelocity, sleep, spawn, to, with


## util\fn_cas.sqf

- commands (60): agltoasl, alive, allowdamage, and, asltoagl, call, case, cos, createvehicle, createvehiclecrew, crew, damage, deletevehicle, direction, disableai, do, drop, else, engineon, false, find, fire, for, foreach, format, from, get, getdir, getpos, getterrainheightasl, if, land, mapgridposition, or, params, player, position, private, random, select, setposasl, setvectordir, setvectordirandup, setvelocity, side, sin, sleep, spawn, switch, then, time, to, true, vectoradd, vectordiff, vectordotproduct, vectormultiply, vectornormalized, while, with


## util\fn_guidedmissile.sqf

- commands (46): agltoasl, alive, ammo, and, apply, asltoagl, call, createvehicle, damage, diag_deltatime, diag_ticktime, else, exitwith, eyepos, fire, foreach, from, get, getposasl, if, in, isequalto, lineintersectssurfaces, min, objnull, or, param, player, positioncameratoworld, private, pushback, select, setposasl, setvectordirandup, setvelocity, speed, then, to, true, vectoradd, vectordiff, vectormultiply, vectornormalized, vehicle, velocity, with


## util\fn_heal.sqf

- commands (9): default, else, if, local, params, player, remoteexeccall, setdamage, then

- external fns: ace_medical_treatment_fnc_fullHealLocal


## util\fn_isenemy.sqf

- commands (10): alive, captive, getfriend, group, if, params, player, side, to, true


## util\fn_loot.sqf

- commands (54): addbackpackcargoglobal, additemcargoglobal, addmagazineammocargo, addweaponwithattachmentscargoglobal, alive, alldeadmen, and, assigneditems, backpack, backpackcargo, backpacks, call, captive, civilian, deletevehicle, distance, else, everycontainer, false, foreach, from, get, getfriend, getvariable, goggles, group, headgear, if, isplayer, itemcargo, items, lifestate, magazinesammo, magazinesammocargo, nearentities, nearestobjects, or, params, player, private, remoteexeccall, select, set, setunitloadout, setvariable, side, then, true, uniform, units, vehicle, vest, weaponsitems, weaponsitemscargo

- setVariable: HMN_looted

- getVariable: ACE_isUnconscious, HMN_looted, incapacitated

- external fns: BIS_fnc_basicBackpack


## util\fn_mapclick.sqf

- commands (17): addmissioneventhandler, and, call, exitwith, false, hint, if, isnil, nil, openmap, params, position, removemissioneventhandler, then, true, while, with

- event handlers: Map, MapSingleClick


## util\fn_myvehicle.sqf

- commands (19): alive, call, cursorobject, distance, exitwith, get, getvariable, if, in, iskindof, isnull, missionnamespace, objectparent, objnull, or, player, private, spawn, vehicle

- getVariable: HMN_lastVehicle


## util\fn_radioplaylist.sqf

- commands (0): 


## util\fn_spawnvehicle.sqf

- commands (59): alive, behaviour, call, case, configfile, createvehicle, createvehiclecrew, crew, deletevehicle, direction, do, driver, else, emptypositions, engineon, findif, format, get, getdir, getnumber, getposatl, getrelpos, gettext, getvariable, gunner, if, in, iskindof, isnull, isplayer, missionnamespace, moveinany, moveindriver, moveout, name, not, objectparent, objnull, params, player, private, pushback, select, set, setdir, setposatl, setvariable, setvelocity, setvelocitymodelspace, spawn, switch, then, true, vectoradd, vectormagnitude, vectormultiply, vectornormalized, vehicle, velocity

- setVariable: HMN_spawned

- getVariable: HMN_lastSpawned

- external fns: A3A_fnc_AIVehInit, CBA_fnc_setStatusEffect


## util\fn_srva3a.sqf

- commands (15): and, call, case, civilian, do, exitwith, if, isserver, max, min, params, publicvariable, remoteexec, round, switch

- external fns: A3A_fnc_commsMP, A3A_fnc_updatePreference


## util\fn_srvweather.sqf

- commands (16): exitwith, fog, for, forceweatherchange, if, isserver, lightnings, overcast, params, priority, rain, setfog, setlightnings, setovercast, setrain, while


## util\fn_srvzeus.sqf

- commands (26): activatedaddons, addcuratoraddons, addcuratoreditableobjects, allunits, and, assigncurator, creategroup, createunit, exitwith, getassignedcuratorlogic, getplayeruid, if, isnull, isserver, owner, params, player, private, setvariable, sidelogic, then, true, unassigncurator, units, vehicles, with

- setVariable: Addons, owner


## util\fn_superweapon.sqf

- commands (80): addcamshake, addforce, agltoasl, and, asltoagl, call, case, count, createvehicle, createvehiclelocal, damage, deletevehicle, distance2d, do, else, engineon, false, for, foreach, format, from, getpos, getposasl, getposatl, if, in, iskindof, isnull, local, max, nearentities, nearestobjects, nearestterrainobjects, objectparent, objnull, or, params, player, position, private, random, remoteexeccall, round, select, selectrandom, set, setdamage, setdir, setdropinterval, sethitpointdamage, setlightambient, setlightbrightness, setlightcolor, setlightdaylight, setparticlecircle, setparticleparams, setparticlerandom, setpilotlight, setpos, setposatl, setvelocity, sleep, spawn, switch, switchlight, then, time, to, true, unitisuav, vectoradd, vectorcrossproduct, vectordiff, vectormagnitude, vectormultiply, vectornormalized, vehicle, vehicles, velocity, while


## util\fn_teleport.sqf

- commands (38): agltoasl, alive, and, asltoagl, driver, effectivecommander, else, false, foreach, getpos, getposasl, getvariable, group, if, in, isnull, isplayer, max, missionnamespace, moveout, objectparent, or, param, params, player, position, private, random, remoteexeccall, select, setposasl, setvelocity, then, true, units, vectoradd, vehicle, vehicles

- getVariable: HMN_tpSquad


## util\fn_vehiclecatalog.sqf

- commands (38): and, apply, case, classname, configclasses, configfile, configname, configsourcemod, createhashmap, createhashmapfromarray, default, do, exitwith, faction, foreach, from, get, getnumber, gettext, if, in, iskindof, isnil, mod, modparams, name, param, private, pushback, select, set, sort, switch, then, true, vehicle, vehicles, weapons


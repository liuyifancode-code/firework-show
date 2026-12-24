#pragma once
// Native edition. Stable identifiers keep local playlists and favorites valid.
enum EffectId { E_chrys, E_peony, E_willow, E_thousand, E_jelly, E_heart, E_meteor, E_crown, E_bee, E_pistil, E_palm, E_cross, E_leaves, E_smile, E_butterfly, E_saturn, E_star, E_gatling, E_jelly5, E_ballet, E_rose, E_cloud, E_titan, E_rocket, E_step, E_wand, E_fountain, E_square, E_long, E_cracker, E_door, E_bless, E_lion, E_roll, E_dragon, E_candle, E_cold, E_day, E_cake, E_wish, E_tree, E_hills, E_fan, E_tri, E_love, E_wing, E_king, E_moon, E_wall, E_milan, E_goldfan, E_falls, E_curtain, E_rain, E_peak, E_peacock, E_giant, E_symphony, E_fish, E_azure, E_halo, E_medusa, E_orbit, E_encore, E_liuyang, FX_COUNT };
constexpr struct Entry { const wchar_t *name, *detail, *tags; int group; float seconds; } items[] = {
 {L"菊花",L"金色长线从花芯向外铺开，末梢闪烁成星。",L"礼花弹 金菊 chrys",0,4.4f},
 {L"牡丹",L"玫红光点均匀绽成圆球，干净收光，不留尾焰。",L"礼花弹 peony",0,3.6f},
 {L"垂柳",L"柔软的细金丝舒展后随风低垂，久久不散。",L"金柳 柳 礼花弹 willow",0,11.0f},
 {L"千轮菊",L"一声主响过后，小花团在同一瞬间密集盛开。",L"礼花弹 千轮 thousand",0,5.2f},
 {L"水母",L"蓝紫色的透明伞盖下，细长触须轻摆下沉。",L"水母烟花 jelly",2,7.4f},
 {L"爱心",L"两层红粉色光点，在空中勾勒心形。",L"心形 爱情 heart",1,4.8f},
 {L"蓝色流星雨",L"一排排冰蓝流星从高空斜落，拖出细碎星尾。",L"星雨 无人机 meteor",2,6.5f},
 {L"锦冠",L"密集金星撑成伞形，在低空渐次熄灭。",L"冠 礼花弹 crown",0,8.6f},
 {L"飞游星",L"一群柠黄和青绿色的光点，各自旋转游走。",L"蜂 蜜蜂 bee",0,5.8f},
 {L"八重芯",L"粉蓝、紫和金色的多重球芯由内向外绽开。",L"礼花弹 多层 花芯 pistil",0,4.4f},
 {L"棕榈",L"一道粗壮金尾托起树冠，大叶片弧形向外展开。",L"礼花弹 棕榈树 palm",0,6.2f},
 {L"十字星",L"星点在半空短暂停留，再各自裂成四道银光。",L"礼花弹 十字花 cross",0,4.9f},
 {L"落叶",L"橙红光点忽明忽暗，随风左右摇落。",L"礼花弹 leaves",0,7.0f},
 {L"笑脸",L"金色圆脸里亮起眼睛和弯弯的笑容。",L"微笑 smile",1,4.8f},
 {L"蝴蝶",L"两对渐变彩翼向左右展开，点亮细长的触角。",L"蝶舞 butterfly",1,5.0f},
 {L"土星环",L"冰蓝色星球外绕着一道倾斜的金环。",L"星球 saturn",1,5.2f},
 {L"五角星",L"双层星形轮廓亮起，星尖向外飞出短芒。",L"星星 star",1,4.9f},
 {L"加特林",L"密集彩色曳光连发，快速扫过天际。",L"连发 旋转 gatling",2,5.8f},
 {L"奥运水母",L"五色小水母并排升起，高低呼应。",L" jelly5",2,6.7f},
 {L"水母芭蕾",L"成群彩色小伞轻盈旋升，两翼交错飞舞。",L" ballet",2,6.2f},
 {L"玫瑰音乐水母",L"玫红伞盖逐个绽开，开启声音可听到钟琴旋律。",L" rose",2,8.5f},
 {L"七彩祥云",L"一簇簇七彩烟羽在高处翻卷，金色细丝从云中落下。",L"日景 彩烟 cloud",2,11.0f},
 {L"金钛柳",L"亮银火芯溅出细密金雨，垂落间接连闪光。",L"金柳 titan",2,8.2f},
 {L"太空熊",L"火箭带着螺旋尾迹冲天，顶端爆出蓝金星簇。",L"火箭 升空 rocket",2,4.8f},
 {L"步步高升",L"旋升、回落，再起飞。三次跳跃逐次升高。",L"三步飞 旋转 step",2,6.8f},
 {L"仙女棒",L"手持仙女棒缓慢挥动，第一人称下可用鼠标作画。",L"手持 近景 wand",3,10.0f},
 {L"喷花",L"从同一点持续喷出银白色火柱和金色碎星。",L"喷泉 冷光 fountain",3,8.5f},
 {L"方方得利",L"四束彩色喷泉依次接力，最后一起亮起。",L"喷花 square",3,13.0f},
 {L"超级5分钟",L"五分钟长喷花，交替变色。可随时清空停止。",L"喷花 五分钟 long",3,300.0f},
 {L"鞭炮",L"一串低空爆闪迅速向前传递，尾声响起重炮。",L"爆竹 cracker",3,4.6f},
 {L"大年初一开门炮",L"先短促连响，再用三声低沉重响收尾。",L"爆竹 鞭炮 door",3,4.2f},
 {L"五福临门",L"五组红金爆竹依次点亮，结尾五处同时闪光。",L"爆竹 鞭炮 bless",3,5.2f},
 {L"醒狮炮",L"点点红星随着鼓点一轻一重地跳跃。",L"爆竹 鞭炮 lion",3,5.3f},
 {L"龙滚花",L"沿曲线翻滚的金红火星，逐段炸出碎芒。",L"爆竹 鞭炮 roll",3,5.3f},
 {L"巨龙炮",L"两列爆点从两边向中间靠拢，汇成一簇红光。",L"爆竹 鞭炮 dragon",3,5.0f},
 {L"罗马烛光",L"从同一处按固定节拍向空中逐颗吐出彩星。",L"罗马烛光 单管 candle",3,7.5f},
 {L"舞台冷光",L"银白细柱沿舞台排开，交错升起。",L"冷焰火 喷花 cold",3,7.2f},
 {L"日景烟花",L"白昼中出现几道向外铺开的彩烟扇面。",L"日景 彩烟 day",2,9.8f},
 {L"组合烟花",L"左右扫射、齐放、重叠开花，依次推进。",L"盆花 礼花弹 cake",4,9.1f},
 {L"黄金许愿树",L"金色主干向上生长，多层枝梢开出许愿花。",L"许愿树 wish",4,7.9f},
 {L"苦情巨树",L"桃粉树冠从两侧合拢，散成一阵花瓣雨。",L"树 tree",4,8.7f},
 {L"千里江山图",L"红色彗星穿过金色花丛，青绿烟火勾勒山形。",L"山水 青绿 hills",4,8.3f},
 {L"银扇",L"银白光带自中心向两翼铺成两重扇面。",L"扇形 fan",4,5.8f},
 {L"楼兰三色",L"琥珀、石榴红、孔雀蓝依次绽放，最后齐开。",L"三色 tri",4,7.4f},
 {L"此生不换",L"彩翼花环、蓝星金尾、许愿树与银色垂瀑接力。",L"爱心 七夕 love",4,21.0f},
 {L"天使的翅膀",L"红色低弧托起金银羽翼，星尖向两边舒展。",L"翅膀 wing",4,6.8f},
 {L"超级盆花王",L"蓝色星头带出细长弧线，数层银蓝星雨交错落下。",L"组合烟花 king",4,10.2f},
 {L"九天揽月",L"九道金线交会天顶，月环外低垂成一片流苏。",L"圆月 moon",4,7.8f},
 {L"彩烟墙",L"成排彩烟从低处直上，逐渐相连成一整面幕墙。",L"日景 白天 彩烟 婚礼",5,10.6f},
 {L"米兰之夜",L"金冠铺底，红、紫、蓝色星群接续在花心绽开。",L"米兰 礼花 求婚 金色",5,10.9f},
 {L"金色扇形烟花",L"两侧金光同时铺开，明亮的白金碎星沿扇缘散落。",L"扇形烟花 金扇 求婚",5,5.7f},
 {L"瀑布烟花",L"金银丝从高空成片落下，穿过薄烟，长尾渐渐熄灭。",L"高空瀑布 金瀑 求婚",5,10.2f},
 {L"冷焰火瀑布",L"在水面上方悬挂一幅细密的银白色流光幕。",L"冷焰火烟花 悬挂式 冷光 瀑布",5,10.5f},
 {L"雨点烟花",L"先是一层层淡金花团，随后散成一片慢慢坠落的星雨。",L"雨点 金雨 求婚",5,9.3f},
 {L"日照金山",L"一束蓝星拖着金尾斜上，数朵金菊依次点亮上沿。",L"金山 日照 金蓝",5,8.6f},
 {L"金尾蓝孔雀",L"金色轨迹左右扫开，蓝色的星尖在空中画出弧形。",L"蓝孔雀 开屏 蓝金",5,10.9f},
 {L"三尺玉",L"一枚巨大的银色礼花从中心向外延展，细线低垂成瀑。",L"三尺玉 大玉 银菊",5,10.6f},
 {L"彩虹交响曲",L"多组不同颜色的焰尾交错升空，银星穿过彩色烟气。",L"彩虹 彩色 合奏",5,9.4f},
 {L"蓝芯银鱼",L"冷蓝焰芯上方，成群的银色光点游动，短促闪烁后散开。",L"蓝星银鱼 蓝心银鱼 银鱼",5,8.9f},
 {L"蔚蓝星海",L"青蓝花芯与深蓝外圈先后绽开，放射状蓝光照亮夜空。",L"许幻山蓝色烟花 蓝色礼花",5,7.3f},
 {L"彩翼花环",L"一簇簇彩色羽状火光围成一个带弧度的空心花环。",L"七夕 此生不换 彩色 礼花",5,7.4f},
 {L"金雨水母",L"红星点亮金色伞沿，垂下细长发光的触须。",L"水母烟花 水母 金雨",5,8.2f},
 {L"星环之恋",L"交错的升空光束托起双层红心，金色光环绕心而过。",L"爱心 求婚 金环",1,6.1f},
 {L"银瀑谢幕",L"一整排紫色亮点从左到右盛开，化作下垂的银白花瀑。",L"此生不换 终章 银柳",5,10.6f},
 {L"浏阳·火树银花",L"七道金柱托起成簇银花，飞瀑渐落，红白高花与绿光环收尾。",L"浏阳 火树银花 不夜天 银花 大招",5,20.8f},
};
static_assert(FX_COUNT==65&&sizeof(items)/sizeof(items[0])==FX_COUNT);
constexpr const wchar_t* styleName(int id,int style){
 if(style==4)return L"自动变换";
 if(style<=0||style>4)return id==E_liuyang?L"银花原景":L"经典";
 struct Labels{const wchar_t* names[3];};
 Labels names={L"双芯分色",L"逐瓣变彩",L"重瓣花冠"};
 if(id==E_bee||id==E_cross||id==E_palm||id==E_leaves||id==E_thousand)names={L"双生花",L"五星连珠",L"八方锦簇"};
 if(id==E_willow||id==E_crown||id==E_titan)names={L"双层柳",L"波浪垂柳",L"六重流苏"};
 if(items[id].group==1||id==E_moon)names={L"三影相伴",L"追光星环",L"繁星花边"};
 if(id==E_jelly||id==E_ballet||id==E_rose||id==E_jelly5)names={L"双生伞",L"旋舞裙边",L"水母群游"};
 if(id==E_meteor)names={L"反向曳星",L"天顶放射",L"双向星雨"};
 if(id==E_wand||id==E_square||id==E_cold||id==E_fountain||id==E_long)names={L"双色分叉",L"旋转流光",L"脉冲星芒"};
 if(id>=E_cracker&&id<=E_dragon)names={L"左右连响",L"回旋连爆",L"双翼飞花"};
 if(id==E_milan||id==E_fish||id==E_rain||id==E_cloud||id==E_halo)names={L"两翼展开",L"环形追色",L"层叠云海"};
 if(id==E_liuyang)names={L"双树映月",L"虹色星瀑",L"万树齐花"};
 if(id==E_giant||id==E_medusa||id==E_falls||id==E_azure)names={L"双冠相映",L"七星连珠",L"星河满天"};
 if(id==E_tree||id==E_wish)names={L"双枝相依",L"琉璃树影",L"繁花满树"};
 if(id==E_peak||id==E_king||id==E_wing||id==E_fan||id==E_goldfan||id==E_peacock)names={L"双扇对开",L"波浪追光",L"重叠羽扇"};
 if(id==E_gatling||id==E_candle||id==E_step||id==E_wall||id==E_curtain||id==E_cake||id==E_day||id==E_hills||id==E_tri||id==E_symphony||id==E_love||id==E_encore)
   names={L"双彩交错",L"回旋追色",L"层层盛放"};
 return names.names[style-1];
}

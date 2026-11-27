/* 镇民台词、能点的东西的文字：由 tools/export-talk.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_talk.h"

static const char *const XIAOMAN_HELLO[] = {
    "城里人？站台时刻牌刚擦干净别蹭脏啦——外头沙土大得很，小心把你那双新鞋弄灰咯。",
    "东边画报上那些玻璃橱窗可真漂亮呀……不过这儿的古神翼龙比画报里的鸽子神气多啦！",
    "哎，别偷偷瞄我的素描本！上面才不是乱涂的小鸭子呢！",
};
static const char *const XIAOMAN_ANY[] = {
    "我最爱蹲在路边画恐龙素描啦，盼着有一天能画满一整本！",
};
static const char *const XIAOMAN_CHAT[] = {
    "麦穗表姐老以为我没看见她把好布料都留给我缝新裙子，其实我心里门儿清。",
    "石头那家伙整天摆张臭脸装大人，被暴晒晕过两回还不肯听人劝。",
    "老灯伯伯看着黑沉沉怪吓人，可一问他中生代化石层，他比谁都耐着性子指给你看。",
};
static const df_line XIAOMAN_DAY0[] = {
    {"xiaoman", "今早画古神翼龙时它一口叼走了我的炭笔，追着绕站台跑了两圈才用一颗野草莓换回来。"},
};
static const df_line XIAOMAN_DAY1[] = {
    {"xiaoman", "把白砚老师寄来的潮汐画稿夹进画册，墨香里还混着海盐味。"},
};
static const df_say XIAOMAN_DAYS[] = {{XIAOMAN_DAY0, 1}, {XIAOMAN_DAY1, 1}};

static const char *const ATUO_HELLO[] = {
    "别挡马道！我这趟赶着送包裹去东口，有事等我兜一圈回来再说！",
    "牛仔帽戴稳点儿！红砂风一吹起来，帽檐比帆船还爱往天上飞！",
    "新来的朋友，记着去西河湾时别踩着溪边滑苔石，前儿我差点栽一跟头！",
};
static const char *const ATUO_ANY[] = {
    "外头风景宽敞着呢，随时喊我一起跑红砂坡！",
};
static const char *const ATUO_CHAT[] = {
    "只要脚底踩稳红砂坡，哪儿不能当家？……嘴上这么说，鞋底还是老朝这镇子转。",
    "白骨旱溪那段路，骨笛派的警戒桩跟铁轨测绘钉快插到一块儿了，火药味冲得很。",
    "棉婶偶尔塞我兜里的热草饼，硬了也比外头买的香。",
};
static const df_line ATUO_DAY0[] = {
    {"atuo", "昨晚在红砂岩窝打地铺，微肿头龙硬把整条缰绳拖回镇里，搞得我今早差点找不着马。"},
};
static const df_line ATUO_DAY1[] = {
    {"atuo", "帮棉婶顺手捎了捆干草，她又塞给我两个烫手的热麦饼。"},
};
static const df_say ATUO_DAYS[] = {{ATUO_DAY0, 1}, {ATUO_DAY1, 1}};

static const char *const MAISUI_HELLO[] = {
    "打听消息按碗算。不点汤水又不搭手剥苏铁果的话，站边上别挡着热气。",
    "灶台油烟大，新来的小心溅着辣汤汁，要吃饭直接把银元摆柜面上！",
    "别瞎翻我的干辣椒筐，辣哭了可不管递毛巾。",
};
static const char *const MAISUI_ANY[] = {
    "锅底火正旺呢，想打听谁的忌口先点碗汤。",
};
static const char *const MAISUI_CHAT[] = {
    "别光顾着往荒野跑，累了就回镇上闻闻热汤味、歇歇脚。",
    "小满这丫头嘴上嫌镇里土，抽屉底全是对着慈母龙画的素描，我早瞧见了。",
    "后门那只慈母龙最乖，刚破壳的小家伙饿了都往它怀里拱。",
    "九筒天天嚷着开新牌局，其实赢来的烤豆子全拿去逗桌下那只伶盗龙开心了。",
};
static const df_line MAISUI_DAY0[] = {
    {"maisui", "今早慈母龙叼来两颗野辣椒扔进菜筐，辣得我连打三个喷嚏。"},
    {"maisui", "昨天那两颗野辣子熬出来的汤底，老姜居然多喝了半碗。"},
};
static const df_line MAISUI_DAY1[] = {
    {"maisui", "清点腊肉架才发现少了一串，不用问，八成是九筒拿去喂小盗龙了。"},
};
static const df_line MAISUI_DAY2[] = {
    {"maisui", "矿窖壁上渗出一点白盐花，老灯说那是地下古海层在喘气。"},
};
static const df_say MAISUI_DAYS[] = {{MAISUI_DAY0, 2}, {MAISUI_DAY1, 1}, {MAISUI_DAY2, 1}};

static const char *const JIUTONG_HELLO[] = {
    "别在柜台前发呆，想买套索交现钱，想套近乎先陪我洗两圈豆子牌。",
    "这顶紫圆顶礼帽是招牌，可别瞎碰——里头藏着老哥半辈子牌运呢！",
    "外头荒原风硬，没多带两根麻绳套索可别怪老哥没提醒你。",
};
static const char *const JIUTONG_ANY[] = {
    "货架全在后头，麻绳套索和热黑咖样样齐。",
};
static const char *const JIUTONG_CHAT[] = {
    "套索得等野生恐龙累喘气再甩，满力气往上硬套纯属把银元往风里抛。",
    "白盐湾那边的海风能刮裂木头，等你要过秤砣守的山口，先多备点干粮和套索。",
    "别看老姜黑着脸像块铁，他夜里其实偷偷放过不少迷路幼龙进谷。",
};
static const df_line JIUTONG_DAY0[] = {
    {"jiutong", "今天教伶盗龙用尾羽扫桌角，结果它把麦穗晾的辣椒扫掉一筐，差点被锅铲追三条道。"},
};
static const df_line JIUTONG_DAY1[] = {
    {"jiutong", "算盘珠子拨断了一颗，正好拿半块圆琥珀磨个顶珠补上。"},
};
static const df_say JIUTONG_DAYS[] = {{JIUTONG_DAY0, 1}, {JIUTONG_DAY1, 1}};

static const char *const LAOJIANG_HELLO[] = {
    "证件摆桌角，进出东门记得看天色。有捡到别人掉的物件放这儿，少添乱就是帮忙。",
    "站前火车每天准点响笛，可别把随身麻绳丢在铁轨枕木上，回头包头龙得替你叼回来。",
    "南芦苇滩跟西河湾水浅泥滑，新手没带黑咖少往草深处扎。",
};
static const char *const LAOJIANG_ANY[] = {
    "镇上平安无事，就是最大的好消息。",
};
static const char *const LAOJIANG_CHAT[] = {
    "包头龙抗重撞铜墙铁壁似的，偏偏怕掉进雨后软泥潭，走白骨旱溪一定留神脚下。",
    "每晚我在院里数门灯不是查谁偷懒，是心里记着哪盏灯底下还有孩子没歇。",
    "外头铁轨要修、骨笛要护山，两边喊得震天响，最后倒霉的还不是镇里的百姓和龙群？",
};
static const df_line LAOJIANG_DAY0[] = {
    {"laojiang", "包头龙昨晚蹲在东门跟一只路过的小刺猬对瞪了半宿，天亮谁也没动地方。"},
};
static const df_line LAOJIANG_DAY1[] = {
    {"laojiang", "门缝底下又多了一张没署名的地质裂隙警示纸条……除了老灯还能有谁这手笔。"},
};
static const df_say LAOJIANG_DAYS[] = {{LAOJIANG_DAY0, 1}, {LAOJIANG_DAY1, 1}};

static const char *const CHENGTUO_HELLO[] = {
    "站住，闲鸭莫靠近断轨闸口！没本事保住自己伙伴的，老子一概不给开道！",
    "少拿花里胡哨的城里玩意儿晃眼，走镖看的是套索稳不稳、干粮硬不硬。",
};
static const char *const CHENGTUO_ANY[] = {
    "保命靠真本事和实在干粮，可不是靠吹牛皮。",
};
static const char *const CHENGTUO_CHAT[] = {
    "牛皮硬套索贵是贵了点，真碰上高阶狂暴龙，普通麻绳一甩就挣断了！",
    "北方盾龙背甲上那片红棕色是从远古化石里一路带到今儿的保护色，跟老子的披风绝配。",
    "铁桂那疯娘们儿想一锤子炸开龙巢修直轨，这回要不是看在阿拓面上，我早拿扁担拦路了。",
};
static const df_line CHENGTUO_DAY0[] = {
    {"chengtuo", "拿块白盐砂把北方盾龙肩棘磨得锃亮，它舒服得喉咙里呼噜呼噜打响。"},
};
static const df_line CHENGTUO_DAY1[] = {
    {"chengtuo", "清点岔道闸锁油润不润，免得下回装甲矿车卡死在半途。"},
};
static const df_say CHENGTUO_DAYS[] = {{CHENGTUO_DAY0, 1}, {CHENGTUO_DAY1, 1}};

static const char *const MIANSHEN_HELLO[] = {
    "外头砂石利、野龙又性烈，没我的准话可别急着往红砂牧道东边猛钻。",
    "新来的客人，东南角围栏那三只幼龙顽皮得很，摸它们时小心别被叼走纽扣。",
    "日头毒得很，出门多带壶清水，别学年轻牛仔空着肚子往外蹿。",
};
static const char *const MIANSHEN_ANY[] = {
    "幼龙按时喂、按时睡，日子稳稳当当比啥都强。",
};
static const char *const MIANSHEN_CHAT[] = {
    "荒野散牧固然野火泥洪威风，可牧栏精饲骨板硬实，选哪条路全看你和伙伴合不合拍。",
    "镇西绿洲水土养人，吹过来的晚风都带着一股青草香。",
    "阿拓那孩子总觉得自己是个没根的游魂，其实哪次棚顶松了瓦他没偷偷替我按实？",
    "后山那口七彩热泉泡泡脚可解乏啦，只是别把热茶杯落进泉水里。",
};
static const df_line MIANSHEN_DAY0[] = {
    {"mianshen", "今早把板龙爱吃的圆润鹅卵石洗了一盆晒在棚门口，刚破壳的小龙也跟着啃了半天。"},
};
static const df_line MIANSHEN_DAY1[] = {
    {"mianshen", "清点完镇上新收的玉米麦饼，又偷偷往阿拓的鞍袋边放了一包。"},
};
static const df_say MIANSHEN_DAYS[] = {{MIANSHEN_DAY0, 1}, {MIANSHEN_DAY1, 1}};

const df_folk DF_FOLK[] = {
    {"xiaoman", "小满", 5, XIAOMAN_HELLO, 3, XIAOMAN_ANY, 1, XIAOMAN_CHAT, 3, XIAOMAN_DAYS, 2},
    {"atuo", "阿拓", 4, ATUO_HELLO, 3, ATUO_ANY, 1, ATUO_CHAT, 3, ATUO_DAYS, 2},
    {"maisui", "麦穗", 1, MAISUI_HELLO, 3, MAISUI_ANY, 1, MAISUI_CHAT, 4, MAISUI_DAYS, 3},
    {"jiutong", "九筒", 2, JIUTONG_HELLO, 3, JIUTONG_ANY, 1, JIUTONG_CHAT, 3, JIUTONG_DAYS, 2},
    {"laojiang", "老姜", 3, LAOJIANG_HELLO, 3, LAOJIANG_ANY, 1, LAOJIANG_CHAT, 3, LAOJIANG_DAYS, 2},
    {"chengtuo", "秤砣", 9, CHENGTUO_HELLO, 2, CHENGTUO_ANY, 1, CHENGTUO_CHAT, 3, CHENGTUO_DAYS, 2},
    {"mianshen", "棉婶", 6, MIANSHEN_HELLO, 3, MIANSHEN_ANY, 1, MIANSHEN_CHAT, 4, MIANSHEN_DAYS, 2},
};
const int DF_NFOLK = 7;

static const df_line S_ROUTE1_6_7[] = {
    {NULL, "落日镇大钟车站：每日清晨蒸汽机车鸣笛停靠，沿着月台往东可接通支线列车。"},
};
static const df_line S_ROUTE1_13_7[] = {
    {NULL, "咖啡推车今天没出摊，车把上挂着块木牌：「老板进豆子去了」。"},
};
static const df_line S_ROUTE1_12_8[] = {
    {NULL, "站前杂货与铁壶咖啡摊：现磨黑咖和麻绳套索样样都有。"},
};
static const df_line S_ROUTE1_18_4[] = {
    {NULL, "北面牌坊写着：落日镇公所 · 东厢育龙马厩合院。"},
};
static const df_line S_ROUTE1_27_8[] = {
    {NULL, "红瓦大酒馆门廊：往下就是麦穗与九筒守着的地下老银矿热汤夜市。"},
};
static const df_line S_ROUTE1_31_2[] = {
    {NULL, "北山路牌：往北翻过山道直通后山松林与雾气汤泉。"},
};
static const df_line S_ROUTE1_2_9[] = {
    {NULL, "西河路牌：顺着大道往西走就能进西河湾古苏铁秘林。"},
};
static const df_line S_ROUTE1_17_24[] = {
    {NULL, "南渡路牌：沿着十字大道往南直通南芦苇浅滩与篝火渡口。"},
};
static const df_line S_ROUTE1_34_8[] = {
    {NULL, "镇公告栏上贴着几张荒原行路告示，纸角被风吹得哗啦响。"},
};
static const df_line S_ROUTE1_39_9[] = {
    {NULL, "东门路牌：前去红砂牧道 · 苏铁草甸（野生恐龙出没，小心风沙）。"},
};
static const df_line S_ROUTE1_4_14[] = {
    {NULL, "钻进小屋的木床，被子晒过太阳，一躺下就睡着了……"},
};
static const df_line S_ROUTE1_12_14[] = {
    {NULL, "落日镇邮局信箱：白砚给小满寄来的白垩潮汐画稿就从这儿收发。"},
};
static const df_line S_ROUTE1_34_14[] = {
    {NULL, "谷仓的买卖窗口关着，棉婶在里头忙着给小龙添草料。"},
};
static const df_line S_ROUTE1_33_15[] = {
    {NULL, "牧场干草谷仓：屋檐下堆着香喷喷的干草，暖棚里干净敞亮。"},
};
static const df_line S_ROUTE1_7_19[] = {
    {NULL, "木头储物箱：杉木盖板上落着薄薄红砂，铜扣擦得锃亮。"},
};
static const df_line S_ROUTE1_9_21[] = {
    {NULL, "绿洲老柳池塘：水清草深，柳枝垂在水面上轻轻晃荡。"},
};
static const df_line S_ROUTE1_9_18[] = {
    {NULL, "池塘边的旧木墩：老柳树荫刚好遮住日头，吹风最凉快。"},
};
static const df_line S_ROUTE1_25_19[] = {
    {NULL, "你刚凑近左栏，小副栉龙就鼓起腮帮子凑向铁皮水桶——"},
    {NULL, "它拿头顶小骨冠「呜噗」吹出一串跑调的蒸汽汽笛声！"},
    {NULL, "路过的阿拓吓得一激灵，差点把高筒牛仔帽扣进旁边的草料槽里！"},
    {"mianshen", "这憨丫头把站台火车当爹学啦，天天拿空水桶当大喇叭练嗓门，害得老姜昨天多巡了两趟夜！"},
};
static const df_line S_ROUTE1_27_19[] = {
    {NULL, "中间围栏的大石上，小棘龙拿小背帆顶着棉婶晾的半条鱼干。"},
    {NULL, "它假装专心晒太阳，眼珠子还滴溜溜朝旁装无辜！"},
    {"mianshen", "小祖宗哟！我早起翻了三遍水缸找不到的小鱼干，原来顶在你背帆尖上当风向标呢！"},
    {NULL, "小棘龙慌忙拿前爪捂住嘴，尾巴却诚实地「啪嗒啪嗒」拍着泥地，鼻尖还偷偷往小鱼干方向嗅。"},
};
static const df_line S_ROUTE1_29_19[] = {
    {NULL, "「嗖！」小古神翼龙扑下来，叼走了你兜里的半张旧车票！"},
    {NULL, "它落回木桩上歪着脑袋，非要你挠下巴才肯松嘴！"},
    {"mianshen", "这小鬼精得很！专挑外乡旅人兜里最宝贝的小纸片叼，其实就图人家夸它头冠漂亮、顺手挠两下下巴！"},
};
static const df_line S_ROUTE1_36_24[] = {
    {NULL, "南侧老灯小屋：门前晒着几片古老羊齿蕨标本，屋里常点着防潮矿灯。"},
};
static const df_line S_ROUTE1_4_1[] = {
    {NULL, "蒸汽机车停在月台尽头。司炉探出头说：今天的车次发完了，明早再来。"},
};
static const df_line S_ROUTE1_38_10[] = {
    {NULL, "东门旧路牌：木牌被风沙磨得发亮，往东便是红砂牧道。"},
};
static const df_sign SIGNS_ROUTE1[] = {
    {6, 7, {S_ROUTE1_6_7, 1}, 0},
    {13, 7, {S_ROUTE1_13_7, 1}, 0},
    {12, 8, {S_ROUTE1_12_8, 1}, 0},
    {18, 4, {S_ROUTE1_18_4, 1}, 0},
    {27, 8, {S_ROUTE1_27_8, 1}, 0},
    {31, 2, {S_ROUTE1_31_2, 1}, 0},
    {2, 9, {S_ROUTE1_2_9, 1}, 0},
    {17, 24, {S_ROUTE1_17_24, 1}, 0},
    {34, 8, {S_ROUTE1_34_8, 1}, 0},
    {39, 9, {S_ROUTE1_39_9, 1}, 0},
    {4, 14, {S_ROUTE1_4_14, 1}, DF_ACT_SLEEP},
    {12, 14, {S_ROUTE1_12_14, 1}, 0},
    {34, 14, {S_ROUTE1_34_14, 1}, 0},
    {33, 15, {S_ROUTE1_33_15, 1}, 0},
    {7, 19, {S_ROUTE1_7_19, 1}, 0},
    {9, 21, {S_ROUTE1_9_21, 1}, 0},
    {9, 18, {S_ROUTE1_9_18, 1}, 0},
    {25, 19, {S_ROUTE1_25_19, 4}, 0},
    {27, 19, {S_ROUTE1_27_19, 4}, 0},
    {29, 19, {S_ROUTE1_29_19, 3}, 0},
    {36, 24, {S_ROUTE1_36_24, 1}, 0},
    {4, 1, {S_ROUTE1_4_1, 1}, 0},
    {38, 10, {S_ROUTE1_38_10, 1}, 0},
};

static const df_line S_B1_4_3[] = {
    {NULL, "大铜锅咕嘟咕嘟滚着热汤，麦穗在锅边忙着撇浮沫。"},
};
static const df_line S_B1_10_3[] = {
    {NULL, "茶摊上摆着一排粗陶碗，壶嘴还冒着热气。"},
};
static const df_line S_B1_15_3[] = {
    {NULL, "杂货柜上码着套索和灯油，价钱用粉笔写在小黑板上。"},
};
static const df_line S_B1_16_3[] = {
    {NULL, "柜台角上压着一本账簿，翻开那页记满了赊账的名字。"},
};
static const df_line S_B1_6_3[] = {
    {NULL, "铜锅底下炭火劈啪作响，锅沿贴着麦穗手写木牌：热汤先付钱，欠账先剥果。"},
};
static const df_line S_B1_18_9[] = {
    {NULL, "酒窖壁炉旁堆着百年橡木桶，冬天下雪大伙爱挤在绿呢牌桌边喝汤打牌。"},
};
static const df_sign SIGNS_B1[] = {
    {4, 3, {S_B1_4_3, 1}, 0},
    {10, 3, {S_B1_10_3, 1}, 0},
    {15, 3, {S_B1_15_3, 1}, 0},
    {16, 3, {S_B1_16_3, 1}, 0},
    {6, 3, {S_B1_6_3, 1}, 0},
    {18, 9, {S_B1_18_9, 1}, 0},
};

const df_signs DF_SIGNS[] = {
    {"route1", SIGNS_ROUTE1, 23},
    {"b1", SIGNS_B1, 6},
};
const int DF_NSIGNS = 2;

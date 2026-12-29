#include "i18n.h"
#include "pet.h"        // MED_COUNT
#include <Preferences.h>

Lang gLang = LANG_DEFAULT;

// Tabla de cadenas [idioma][id], en el orden de Lang. Los acentos latinos van
// en octal CP437, un byte cada uno (ver i18n.h). nullptr = sale el ingles.
static const char *const STRINGS[LANG_COUNT][STR_COUNT] = {
  // ---------------- EN ----------------
  {
    "Evolving!", "Yum yum!", "It likes it!", "It's hungry!", "Needs a bath!",
    "Worn out...", "Feeling sad...", "A bit chubby...", "It's SHINY!!", "It's happy",
    "THANKS! See you at the farm", "It ran away...", "Bye! Waving goodbye...",
    "EGG", "Legendary egg!?", "Rare egg!", "Tap the egg...", "It moves!", "Almost there!",
    "POKEDEX %u/1025",
    "%s%s Lv.%u",
    "Release %s?", "YES", "NO",
    "SETTINGS", "swipe up: back", "Lang",
    "MEDAL!", "AWESOME!", "%u DAY STREAK!",
    "STREAK %u  best %u", "BOND",
    "AGE %lu days", "tap name: rename",
    "ABILITY", "STR", "END", "SPD", "WGT",
    "MEDALS %d/%d", "tap: back",
    "NAME:", "tap: back",
    "FOOD", "JOY", "ENE", "HYG",
    "PROGRESS", "Lv.%u", "%u min to Lv.%u", "EVOLUTION", "Final form",
    "Ready to evolve!", "All needs >=40 to evolve",
    "Evolves in %ud %uh", "Slip-ups: %u",
    "SND ON", "SND OFF",
    "EVOLVE!", "%s wants to retire", "%s feels abandoned...",
    "Evolve?", "Keep form", "Retire to the farm?", "To the farm", "Stay together",
    "Choose your starter",
    "No sprites", "Load them onto the SD",

    "Feeling sick...",

    "Collect", "Release", "FARM %u", "Farm is empty", "Swap in", "Hatch the egg first",
    "Off to the farm!",

    "Needs an SD card",

    "KANTO", "JOHTO", "HOENN", "SINNOH", "UNOVA", "KALOS", "ALOLA", "GALAR", "PALDEA",

    "SHOP  %ld", "BAG",
    "CANDY", "MEDICINE", "STR POTION", "SPD POTION", "CHARM",
    "EGG", "RARE EGG", "LEGEND EGG",
    "Bought!", "Not enough points", "None left - shop", "Done!", "Already at max", "Not sick",
    "Used on next egg",
    "No partner", "Pick an egg", "SHOP",

    "%u games %u wins", "+%ld points", "New record!",

    "WI-FI", "Phone: join TamaPoke", "open 192.168.4.1", "Wi-Fi saved", "Syncing chess...",
    "Sync failed",
    "Happy New Year!", "Happy Lunar New Year!", "Lantern Festival!", "Happy Valentine's!",
    "Happy Easter!", "Happy Mother's Day!", "Dragon Boat Festival!", "Happy Father's Day!",
    "Happy Canada Day!", "Mid-Autumn Festival!", "Happy Thanksgiving!", "Happy Halloween!",
    "Merry Christmas!", "Happy Birthday %s!",
    "%s DEX DONE!", "+%d pts  Shiny egg!", "SHINY LEGEND",
    "Loves the rain!", "Hates the rain...", "Snow! Yay!", "Brr... so cold", "Lovely sunshine!",
    "STEPS TODAY %lu",
    "ALBUM", "ALBUM %d", "No memories yet",
    "Retired to the farm", "Ran away", "Released", "To the farm",
    "Easygoing", "Glutton", "Playful", "Tidy", "Lazy",
    "Good morning!", "Getting sleepy...", "I want a berry...", "Bath time?", "Play with me!",
    "So tired...", "You won %u games!", "Good games yesterday!", "I love you, %s!", "Hi!",
    "My tummy rumbles", "Let's play!", "I like being clean", "Five more minutes", "What a nice day",
    "Bow", "Flower", "Cap", "Witch hat", "Top hat", "Crown",
    "ACCESSORIES", "OWNED", "WEARING", "Put on!", "Taken off",
    "%s came to visit!",
    "No backup yet", "Restore this backup?", "Restoring...",
    "So comfy~", "FARM HARVEST!", "+%u pts",
    "Hehe~", "Giggle giggle!", "Haha, that tickles!", "Hey, stop it!", "Wheee!",
    "Yummy!", "So fun!", "*big stretch*", "Took my medicine!",
    "HATCH POTION", "Not needed now",
    "LOCKED", "Register every egg Pokemon of", "NEW REGION!",
    "gets tired %u%% slower", "joy drains %u%% slower", "gets sick %u%% less",
    "%u/%u", "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT",
    "STATS", "Raised", "Pokedex", "Shiny", "Regions open", "Regions done", "Best streak", "Medals",
    "Steps", "Chess points", "Farm",
    "tap: open",
    "SYNC NOW", "No new games",
    "also your chess.com name", "Set chess.com name in WI-FI",
    "10,000 steps! +10 pts",
    "ACTIVITIES", "TOURNAMENT", "Win a Mega Stone", "Asleep...", "swipe right: back",
    "MEGA STONE", "MEGA %s%s", "No Mega form", "Already Mega", "MEGA EVOLVED!", "Back to normal",
    "100m DASH", "HURDLES", "50m SWIM", "LONG JUMP", "HIGH JUMP",
    "Speed counts", "Speed and spring", "Speed and stamina", "Power and speed", "Power counts",
    "tap: start", "GO!", "GOLD!", "SILVER", "BRONZE",
    "Got a Mega Stone!", "Today's stone is won", "%u.%u s", "%u.%02u m", "vs %s & %s", "Too tired", "YOU",
    "Bonus: Electric, Fighting", "Bonus: Fighting, Bug", "Bonus: Water, Ice", "Bonus: Fighting, Flying",
    "Bonus: Flying, Psychic", "You +%u%%", "You -%u%%",
    "In the grass: ",
    "Phone steps code",
    "WEIGHTS", "CLIMBING", "DIVING", "SKATING",
    "TORCH RUN", "TRAIL RUN", "Power counts", "Power and speed",
    "Technique counts", "Speed counts", "Stamina counts", "A bit of everything",
    "Bonus: Fighting, Steel, Rock", "Bonus: Rock, Ground, Bug", "Bonus: Water, Psychic, Flying", "Bonus: Ice, Fairy",
    "Bonus: Fire, Dragon", "Bonus: Dark, Ghost, Poison", "%u kg", "%u.%u pts",
    "%u:%02u", "GYMS", "%s GYMS", "Badges %u/8",
    "LEAGUE", "CHAMPION", "swipe: regions", "Win all 8 badges first",
    "Already tried today", "Win the badge before", "Need 2 in the farm", "Elite Four",
    "Champion", "CHALLENGE", "REMATCH", "PICK 2",
    "NEXT", "LINEUP", "Tap yours to swap", "START",
    "%s  Round %u/3", "You win!", "You lose", "tap: continue",
    "Got the %s!", "Also: %s", "Lost. Try again tomorrow", "CHAMPION!",
    "League over. Try tomorrow", "Normal", "Fire", "Water",
    "Grass", "Electric", "Ice", "Fighting",
    "Poison", "Ground", "Flying", "Psychic",
    "Bug", "Rock", "Ghost", "Dragon",
    "Dark", "Steel", "Fairy",
    "%u badges",
    "FUN", "Fish, grow, dig...", "FUN  %ld", "ORCHARD",
    "FISHING", "MINING", "TREASURE", "Grass Bug Ground Poison Fairy",
    "Needs Water Ice Dragon", "Needs Rock Steel Fighting Fire", "Normal Fly Elec Psy Ghost Dark", "%u can go",
    "%u pts", "Won at chess: double luck!", "Played chess: +1 loot", "Play chess for good luck",
    "WHO GOES?", "Out treasure hunting", "%u min left", "%u h left",
    "%u ready", "Back! Collect", "PLANT", "WATER",
    "HARVEST", "Watered", "Ripe!", "Clock not set yet",
    "CAST", "Wait for a bite...", "Now! Tap!", "Great catch!",
    "Just a small one", "DIG", "Tap the rock!", "SET OFF",
    "Back in 1 hour", "COLLECT", "Someone is already out", "You got",
    "STR FRUIT", "END FRUIT", "SPD FRUIT", "GOLD FRUIT",
    "FISH", "PEARL", "MEGA SHARD", "WATER EGG",
    "FOSSIL EGG", "Full today: just a snack", "10 shards = 1 Mega Stone", "STR +3",
    "END +3", "SPD +3", "All +3, so happy!", "So happy!",
    "Yum, so full!",
    "FARM", "%u Pokemon", "RESTORE", "x%u",
    "Good at: %s, %s", "HP %u  ATK %u  DEF %u  SPD %u", "STR %u  END %u  SPD %u", "Try other teammates,",
    "or train with fruits", "Badges", "League titles", "Fun finds",
    "%u h", "%u min",
    "Buy for %u pts?", "Spend %u pts?",
    "POINTS  %ld", "This week", "Chess +%u (won %u)", "Steps +%u  Other +%u", "Shop -%u  Fun -%u",
    "Last week: +%u  -%u", "Most points came from chess!", "Play chess to earn more", "LAST WEEK", "Chess +%u, spent %u",
    "HOCKEY", "%u min today, +%u pts", "%u min today (max reached)",
    "FRIENDS", "Put boards together", "Looking for friends...", "Nobody here yet", "Tap: be friends",
    "Friend, connected", "Friend", "Pair again", "Too far", "Needs update",
    "%s's trainer", "Be friends?", "wants to be friends", "Waiting for YES...",
    "Same on both boards?", "Friends with %s!", "Didn't work, try again", "They said no", "Pair again?",
    "Friend list is full",
    "PLAY", "Hop around together", "GIFT", "From your bag", "RACE",
    "Tournament events", "GYM", "You 2 + friend 1", "PHOTOS", "%u so far",
    "Friend needs update", "Both tap your Pokemon!", "High five!", "Pick a gift", "Your bag is empty",
    "Give it away?", "Waiting for them...", "%s sent you", "%s. Take it?", "Gift delivered!",
    "Not taken: back in your bag", "Got %s!", "%s wants to race", "%s wants a gym", "%s - go?",
    "Waiting for your friend...", "Your friend is busy", "Their Pokemon can't go now", "Your friend left", "Pick 1 from the farm",
    "Won together!", "Lost this time", "No photos yet", "Run!", "Catch!",
    "Dance!",
    "MEET", "Meet and mail", "Visit, card, gift", "Meet once to mail", "No friends yet",
    "SYNC NOW", "Syncing soon", "VISIT", "Send your partner", "POSTCARD",
    "A messenger takes it", "GIFT", "%u on the way", "Pick a messenger", "What to say?",
    "Pick a picture", "%s will take it", "Send it?", "Visit %s?", "Sent! Arrives at the next sync",
    "Too much mail, wait a bit", "Enough visits today", "From %s:", "%s sent you:", "%s's %s came to see you!",
    "A gift came back to your bag", "Tap to open",
    "Hello!", "Miss you!", "Let's play!", "See you tomorrow!", "Good morning!", "Sweet dreams!",
    "Thank you!", "You can do it!", "Happy birthday!", "Had a great day!", "Won at chess today!", "My Pokemon evolved!",
    "BACKUP", "SAVE NOW", "Save a new backup?", "Backup saved", "Backup failed",
    "REWARD", "+%u pts (%u today)", "Hockey +%u  Reward +%u",
    "Can't evolve while asleep", "Its next form is in the farm",
    "City updated", "City not found",
    "END POTION",
    "HIGH", "MEDIUM", "LOW",
    "%uh %umin to Lv.%u",
    "Set up WI-FI first",
    "Register 10 Pokemon of",
    "MINT",
    "One is already in the farm",
    "TRADE",
    "Swap a farm Pokemon",
    "%s wants to trade:",
    "Trade!",
    "You got %s!",
    "No trade this time",
    "%s has that one",
    "Pick a different one",
    "SHINY CANDY",
    "%s is shiny now!",
    "No shiny colours for it",
    "Invite over",  // S_G_INVITE
    "Ready to invite",  // S_G_READY
    "%s: by %u:00",  // S_G_WAIT_FMT
    "Waiting for %s",  // S_G_LATE_FMT
    "%s is staying",  // S_G_STAYING_FMT
    "%s said next time",  // S_G_DECLINED_FMT
    "Again in %u h",  // S_G_AGAIN_FMT
    "%s: on the way",  // S_G_TRAVEL_FMT
    "%s: %u h left",  // S_G_AT_FMT
    "%s is at %s's",  // S_G_AWAY_FMT
    "A whole day",  // S_G_STAY
    "A sleepover",  // S_G_NIGHT
    "A work day",  // S_G_WORK
    "Back today %u:00",  // S_G_TODAY_FMT
    "Back tomorrow %u:00",  // S_G_TOMORROW_FMT
    "Back in 2 days %u:00",  // S_G_LATER_FMT
    "From %u:00",  // S_G_FROM_FMT
    "Invite %s?",  // S_G_ASK_FMT
    "%s invites your Pokemon!",  // S_G_INVITED_FMT
    "Pick one",  // S_G_PICK
    "Next time",  // S_G_NEXT_TIME
    "Send %s to %s's?",  // S_G_GO_FMT
    "Pick a new companion",  // S_G_NEW_COMP
    "Need a farm companion",  // S_G_NEED_COMP
    "%s's %s came to stay!",  // S_GS_WELCOME
    "Bye!",  // S_GS_BYE
    "Waiting for a friend to play",  // S_GS_WAIT
    "I'm back!",  // S_GS_BACK
    "We scored %u goals!",  // S_GS_GOALS
    "We slept in little beds by a lamp.",  // S_GS_BEDS
    "We laid %u bricks!",  // S_GS_BRICKS
    "Team gift: %s",  // S_COOP_GIFT_FMT
    "No more team gifts today",  // S_COOP_GIFT_DONE
    "You've won here before",  // S_COOP_HAD
    "SCENE",  // S_VIEW_SCENE
    "YARD",  // S_VIEW_YARD
    "Just met",  // S_REL_STRANGER
    "Know each other",  // S_REL_KNOWN
    "Good friends",  // S_REL_FRIEND
    "Best friends",  // S_REL_CLOSE
    "PUT IT DOWN",  // S_NEST_PUT
    "Days left: %u",  // S_NEST_DAYS_FMT
    "Ready! Tap the egg",  // S_NEST_READY
    "3 eggs down already",  // S_NEST_FULL
    "Nobody new: open a region",  // S_NEST_LOCKED
    "You found an egg!",  // S_NEST_FOUND
    "One day less to wait",  // S_NEST_POTION
    "One a day per egg",  // S_NEST_TODAY
    "TAP ME!",  // S_NEST_TAP
    "No eggs in the yard",  // S_NEST_NONE
    "Which egg?",  // S_NEST_WHICH
    "Wake it up?",  // S_NEST_WAKE
    "The last one stays",  // S_NEST_LAST
    "Open this egg?",  // S_NEST_OPEN
    "Nobody new",  // S_NEST_NONEW
    "3 eggs for you!",  // S_NEST_GIFT
    "In your bag",  // S_NEST_BAG
    "Eggs waiting",  // S_NEST_ROW
    "NEW!",  // S_HATCH_NEW
    "Common",  // S_RAR_COMMON
    "Rare",  // S_RAR_RARE
    "Legendary",  // S_RAR_LEGEND
    "Baby goes to the farm",  // S_HATCH_FARM
    "%s is already there",  // S_HATCH_WHY_FMT
    "Go back home?",  // S_TRIP_HOME_Q
    "It's a day on the road",  // S_TRIP_DAY
    "Home tomorrow at 7:00",  // S_TRIP_TMRW
    "Home today at 7:00",  // S_TRIP_TODAY
    "GO HOME",  // S_TRIP_HOME
    "STAY A BIT",  // S_TRIP_STAY
    "On the way home",  // S_TRIP_GOING
    "TRAVEL ON",  // S_TRIP_KEEP
    "Set off on a trip?",  // S_TRIP_GO_Q
    "A new place every day",  // S_TRIP_GO_HINT
    "No travel maps yet",  // S_TRIP_NO_MAPS
    "The maps need an update",  // S_TRIP_OLD_MAPS
    "We're here!",  // S_TRIP_HERE
    "Home again!",  // S_TRIP_BACK
    "Clear",  // S_SKY_CLEAR
    "Cloudy",  // S_SKY_CLOUDY
    "Fog",  // S_SKY_FOG
    "Rain",  // S_SKY_RAIN
    "Snow",  // S_SKY_SNOW
    "Storm",  // S_SKY_STORM
    "Day",  // S_SKY_DAY
    "Dusk",  // S_SKY_DUSK
    "Night",  // S_SKY_NIGHT
    "Dawn",  // S_SKY_DAWN
    "New stamp!",  // S_STAMP_NEW
    "Stamped already",  // S_STAMP_HAD
    "MAP BOOK",  // S_HUB_MAPBOOK
    "Stamps %u",  // S_STAMPS_TOTAL_FMT
    "Stamps %u/%u",  // S_MAP_STAMPS_FMT
    "Not open yet",  // S_MAP_LOCKED
    "No postcards yet",  // S_MAP_NO_CARDS
    "tap: postcards",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "SCENE once eggs hatch",  // S_VIEW_EGGS
    "SCENE once back home",  // S_VIEW_TRIP
    "Check the SD card",  // S_TRIP_CHECK_SD
    "Insert SD card, restart",  // S_TRIP_RESTART
    "Travel maps %d/%d",  // S_TRIP_PACKS
    "missing %s",  // S_TRIP_MISSING
    "update %s",  // S_TRIP_UPDATE
    "None left",  // S_NONE
    "Full for today",  // S_FRUIT_FULL_FARM
    "VOICE",  // S_VZ_TITLE
    "Hold to talk",  // S_VZ_HOLD
    "Let go to stop",  // S_VZ_REC
    "Hold it longer",  // S_VZ_SHORT
    "Tap to listen",  // S_VZ_TAP
    "Again",  // S_VZ_AGAIN
    "Send",  // S_VZ_SEND
    "Last message",  // S_VZ_LAST
    "Turn the sound on",  // S_VZ_MUTE
    "Microphone error",  // S_VZ_NOMIC
    "Voice from %s",  // S_VZ_FROM_FMT
    // mi nombre y los apodos
    "Me: %s", "MY NAME:", "NICKNAME:", "Saved! Friends will see it", "Couldn't save it",
    // descanso de los padres
    "Play timer",  // S_PT_TITLE
    "Choose a parent code",  // S_PT_CHOOSE
    "Type it again",  // S_PT_AGAIN
    "Parent code",  // S_PT_CODE
    "Codes don't match",  // S_PT_MISMATCH
    "Wrong code",  // S_PT_WRONG
    "Wait a minute",  // S_PT_WAIT
    "Choose another code",  // S_PT_OTHER
    "Play",  // S_PT_PLAY
    "Rest",  // S_PT_REST
    "Rest now",  // S_PT_NOW
    "START",  // S_PT_START
    "STOP",  // S_PT_STOP
    "Change code",  // S_PT_CHG
    "Timer started",  // S_PT_STARTED
    "Timer off",  // S_PT_STOPPED
    "Code saved",  // S_PT_CODE_OK
    "5 more minutes",  // S_PT_WARN5
    "1 more minute",  // S_PT_WARN1
    "Rest time",  // S_PT_REST_TITLE
    "Back in %u min",  // S_PT_BACK_M_FMT
    "Back in %uh %um",  // S_PT_BACK_HM_FMT
    "Back in %uh",  // S_PT_BACK_H_FMT
    "Time to play!",  // S_PT_DONE
    "%uh %um",  // S_PT_HM_FMT
  },
  // ---------------- ZH ----------------
  // Chino simplificado. Los especificadores van en el orden de la fila
  // inglesa: T(id) se rellena con varargs en un orden fijo en cada llamada. Todo debe estar en GB2312, que es lo que
  // trae la fuente (lo comprueba test/test_tools.py).
  {
    "正在进化！", "好吃！", "它很喜欢！", "肚子饿了！", "该洗澡了！",
    "累坏了...", "好难过...", "有点胖了...", "是异色！！", "心情很好",
    "谢谢！农场见", "它离家出走了...", "拜拜！挥手告别...",

    "蛋", "传说之蛋！？", "稀有的蛋！", "摸摸蛋...", "动了！", "快孵出来了！",

    "图鉴 %u/1025",

    "%s%s Lv.%u",

    "放生%s？", "是", "否",

    "设置", "上滑：返回", "语言",

    "奖章！", "太棒了！", "连续 %u 天！",

    "连续 %u  最高 %u", "羁绊",

    "年龄 %lu 天", "点名字：改名",

    "能力", "力量", "耐力", "速度", "体重",

    "奖章 %d/%d", "点一下：返回",

    "名字：", "点一下：返回",

    "饱食", "心情", "精力", "清洁",

    "成长", "Lv.%u", "%u分钟后 Lv.%u", "进化", "最终形态",

    "可以进化了！", "全部40以上才能进化",

    "%u天%u小时后可进化", "照顾失误：%u",

    "声音开", "声音关",

    "进化！", "%s想去农场养老了", "%s觉得被冷落了...",

    "要进化吗？", "保持原样", "要送它去农场养老吗？", "去农场养老", "继续在一起",

    "选择你的初始宝可梦",

    "没有图片", "请放进SD卡",

    "生病了...",

    "去农场", "放生", "农场 %u", "农场还是空的", "换出来", "先把蛋孵出来",
    "去农场啦！",

    "需要SD卡",

    "关都", "城都", "丰缘", "神奥", "合众", "卡洛斯", "阿罗拉", "伽勒尔", "帕底亚",

    "商店  %ld分", "背包",
    "糖果", "药", "力量药剂", "速度药剂", "异色符",
    "普通蛋", "稀有蛋", "传说蛋",
    "买好了！", "积分不够", "没有了，去商店买", "用好了！", "已经满了", "没有生病",
    "下一颗蛋自动生效",
    "没有伙伴", "选一颗蛋来孵", "去商店",

    "%u盘 赢%u盘", "+%ld分", "创纪录了！",

    "Wi-Fi", "手机连 TamaPoke", "打开 192.168.4.1", "Wi-Fi 已保存", "正在同步棋局...",
    "同步失败",

    "新年快乐！", "春节快乐！", "元宵节快乐！", "情人节快乐！",
    "复活节快乐！", "母亲节快乐！", "端午安康！", "父亲节快乐！",
    "加拿大国庆日快乐！", "中秋节快乐！", "感恩节快乐！", "万圣节快乐！",
    "圣诞快乐！", "%s 生日快乐！",

    "%s图鉴集齐！", "+%d分 送异色传说蛋", "异色传说蛋",

    "下雨真开心！", "讨厌下雨…", "下雪啦，好开心！", "好冷…", "晒太阳真舒服！",

    "今日步数 %lu",

    "回忆录", "回忆录 %d", "还没有回忆",

    "去农场养老了", "离家出走", "放生", "进了农场",

    "性格：乖巧", "性格：贪吃", "性格：爱玩", "性格：爱干净", "性格：懒洋洋",

    "早上好！", "有点困了…", "想吃树果…", "想洗澡…", "陪我玩嘛！",
    "好累呀…", "昨天赢了%u盘，好厉害！", "昨天下棋辛苦啦！", "最喜欢 %s 了！", "嗨！",
    "肚子咕咕叫…", "我们来玩吧！", "我爱干干净净的", "再躺一会儿…", "今天也很开心",

    "蝴蝶结", "小花", "棒球帽", "巫师帽", "礼帽", "皇冠",
    "饰品", "已拥有", "戴着", "戴上了", "摘下了",

    "%s来串门啦！",

    "还没有备份", "用这份备份覆盖现在的进度？", "正在恢复…",

    "好舒服～", "农场收获！", "+%u分",

    "嘿嘿～", "咯咯咯！", "哈哈哈，好痒！", "别闹啦！", "转圈圈～",

    "好吃！", "好开心！", "伸个懒腰～", "自己吃了药！",

    "孵蛋药剂", "现在用不上",

    "未解锁", "集齐上一地区蛋里能孵的宝可梦", "新地区解锁！",

    "精力消耗慢 %u%%", "心情消耗慢 %u%%", "生病几率低 %u%%",

    "%u月%u日", "周日", "周一", "周二", "周三", "周四", "周五", "周六",

    "统计", "养过的宝可梦", "图鉴登记", "异色", "已解锁地区", "集齐地区", "最长连续照顾", "获得奖章",
    "总步数", "下棋赚的积分", "农场",
    "点一下：查看",
    "立即同步", "没有新对局",
    "还能设置 chess.com 名字", "先在 Wi-Fi 里设置 chess.com 名字",
    "走满一万步！+10 分",
    "活动", "锦标赛", "赢了得超级石", "在睡觉...", "右滑：返回",
    "超级石", "超级%s%s", "它没有超级进化", "已经是超级形态", "超级进化！", "变回来了",
    "100米短跑", "跨栏", "50米游泳", "跳远", "跳高",
    "比速度", "比速度和弹跳", "比速度和耐力", "比力量和速度", "比力量",
    "点一下：开始", "开始！", "金牌！", "银牌", "铜牌",
    "获得超级石！", "今天的超级石已拿过", "%u.%u 秒", "%u.%02u 米", "对手：%s、%s", "太累了", "你",
    "电、格斗属性有加成", "格斗、虫属性有加成", "水、冰属性有加成", "格斗、飞行属性有加成",
    "飞行、超能力属性有加成", "你 +%u%%", "你 -%u%%",
    "草丛里有：",
    "手机步数配对码",
    "举重", "攀岩", "跳水", "速度滑冰",
    "火炬长跑", "越野障碍", "比力量", "比力量和速度",
    "比技巧", "比速度", "比耐力", "什么都比一点",
    "格斗、钢、岩石属性有加成", "岩石、地面、虫属性有加成", "水、超能力、飞行属性有加成", "冰、妖精属性有加成",
    "火、龙属性有加成", "恶、幽灵、毒属性有加成", "%u 公斤", "%u.%u 分",
    "%u:%02u", "道馆", "%s道馆", "徽章 %u/8",
    "联盟大赛", "冠军", "左右滑：换地区", "先集齐 8 枚徽章",
    "今天已经挑战过了", "先拿到上一枚徽章", "农场里要有 2 只宝可梦", "四天王",
    "冠军", "挑战", "再挑战", "选两只队友",
    "下一步", "排阵容", "点自己的宝可梦换顺序", "开始",
    "%s  第 %u/3 局", "赢了！", "输了", "点一下：继续",
    "获得%s！", "还得到：%s", "这次输了，明天再来", "你是冠军！",
    "联盟挑战结束，明天再来", "一般属性", "火属性", "水属性",
    "草属性", "电属性", "冰属性", "格斗属性",
    "毒属性", "地面属性", "飞行属性", "超能力属性",
    "虫属性", "岩石属性", "幽灵属性", "龙属性",
    "恶属性", "钢属性", "妖精属性",
    "已有 %u 枚徽章",
    "趣玩", "钓鱼、种果子、挖矿……", "趣玩  %ld分", "果园",
    "钓鱼", "挖矿", "寻宝", "要草、虫、地面、毒、妖精属性",
    "要水、冰、龙属性", "要岩石、钢、格斗、火属性", "要一般、飞行、电、超能力、幽灵、恶属性", "能去 %u 只",
    "%u 分", "下棋赢了：好运翻倍！", "下了棋：收获多 1 个", "下盘棋会带来好运",
    "派谁去？", "出门寻宝去了", "还要 %u 分钟", "还要 %u 小时",
    "%u 块熟了", "回来了，快领取", "种下", "浇水",
    "收获", "浇过水了", "熟了！", "时间还没同步",
    "抛竿", "等鱼上钩……", "上钩了！快点一下！", "钓得好！",
    "只钓到一条小鱼", "开挖", "点石头把它敲开！", "出发",
    "1 小时后回来", "领取", "已经有宝可梦出门了", "收获",
    "力量果", "耐力果", "速度果", "金果",
    "鱼", "珍珠", "超级石碎片", "水属性蛋",
    "化石蛋", "今天吃够了，只填饱肚子", "集齐 10 片自动变成超级石", "力量 +3",
    "耐力 +3", "速度 +3", "三项都 +3，好开心！", "好开心！",
    "好吃，吃得好饱！",
    "农场", "%u 只宝可梦", "恢复备份", "有 %u",
    "擅长：%s、%s", "HP %u  攻 %u  防 %u  速 %u", "力量 %u  耐力 %u  速度 %u", "试试换别的队友，",
    "或者喂果子练能力", "徽章总数", "联盟冠军", "趣玩收获",
    "%u 小时", "%u 分钟",
    "花 %u 分购买？", "花 %u 分？",
    "积分本  %ld分", "本周", "下棋 +%u（赢 %u 盘）", "走路 +%u  其他 +%u", "商店 -%u  趣玩 -%u",
    "上周：赚 %u  花 %u", "积分大多来自下棋，加油！", "多下几盘棋，积分会更多", "上周积分", "下棋赚 %u 分，花了 %u 分",
    "冰球练习", "今天 %u 分钟，+%u 分", "今天 %u 分钟，今天的分已拿满",
    "好友", "两台机器放在一起", "正在等好友…", "还没有看到别人", "点一下成好友",
    "好友，已连上", "好友", "要重新配对", "离得远", "要更新",
    "%s的主人", "要成好友吗？", "想和你成好友", "等对面点\"是\"…",
    "两边一样才对", "和%s成好友了！", "没成功，再试一次", "对面说不要", "要重新配对吗？",
    "好友满了",
    "一起玩", "一起跳一跳", "送礼物", "背包里的东西", "一起比赛",
    "锦标赛的项目", "一起去道馆", "你出两只，好友出一只", "合照", "%u 张",
    "好友要更新", "两人一起点自己的宝可梦！", "击掌！", "挑一样礼物", "背包是空的",
    "要送出去吗？", "等对面收下…", "%s送你", "%s，收下吗？", "礼物送到了！",
    "对面没要，放回背包了", "收到%s！", "%s想一起比赛", "%s想一起去道馆", "%s，去吗？",
    "等好友…", "好友现在没空", "好友的宝可梦现在不能去", "好友走了", "农场里选1只",
    "一起赢了！", "这次输了", "还没有合照", "一起跑！", "传球！",
    "一起跳舞！",
    "见面", "见面、寄信", "串门、明信片、礼物", "见面一次后才能寄", "还没有好友",
    "立即收发", "马上收发", "去串门", "派伙伴过去", "寄明信片",
    "信使送过去", "寄礼物", "还有 %u 个在路上", "挑一个信使", "想说什么？",
    "挑一个小图", "%s来送", "寄出吗？", "去%s家串门吗？", "寄出了！下次收发时送到",
    "信太多了，等一会儿", "今天串门够多了", "%s寄来：", "%s送来：", "%s的%s来看你了！",
    "有个礼物回到背包了", "点一下打开",
    "你好呀！", "想你了！", "一起玩吧！", "明天见！", "早上好！", "好梦！",
    "谢谢你！", "加油！", "生日快乐！", "今天很开心！", "今天下棋赢了！", "我的宝可梦进化了！",
    "备份", "立即备份", "保存一份新的备份？", "备份好了", "备份失败",
    "家长加分", "+%u 分（今天已加 %u 分）", "冰球 +%u  家长 +%u",
    "睡着时不能进化", "进化形态在农场里",
    "城市已更新", "没查到这个城市",
    "耐力药剂",
    "大声", "中等", "小声",
    "%u小时%u分钟后 Lv.%u",
    "先设置 Wi-Fi",
    "登记上一地区的 10 只宝可梦",
    "薄荷",
    "农场里已经有一只了",
    "交换",
    "换一只农场宝可梦",
    "%s 想和你交换：",
    "交换！",
    "换到了 %s！",
    "这次没换成",
    "%s 已经有这种了",
    "换一只不一样的",
    "异色糖",
    "%s 变成异色了！",
    "它没有异色的样子",
    "邀请做客",  // S_G_INVITE
    "可以邀请",  // S_G_READY
    "等%s答复 到%u点",  // S_G_WAIT_FMT
    "等%s的回信",  // S_G_LATE_FMT
    "%s在做客",  // S_G_STAYING_FMT
    "%s说下次吧",  // S_G_DECLINED_FMT
    "%u小时后可再邀请",  // S_G_AGAIN_FMT
    "%s在路上",  // S_G_TRAVEL_FMT
    "%s%u小时后回家",  // S_G_AT_FMT
    "%s在%s家做客",  // S_G_AWAY_FMT
    "玩一天",  // S_G_STAY
    "过夜",  // S_G_NIGHT
    "上班",  // S_G_WORK
    "今天%u点回家",  // S_G_TODAY_FMT
    "明天%u点回家",  // S_G_TOMORROW_FMT
    "后天%u点回家",  // S_G_LATER_FMT
    "%u点起可邀请",  // S_G_FROM_FMT
    "邀请%s？",  // S_G_ASK_FMT
    "%s邀请你的宝可梦！",  // S_G_INVITED_FMT
    "选一只",  // S_G_PICK
    "下次吧",  // S_G_NEXT_TIME
    "让%s去%s家？",  // S_G_GO_FMT
    "选新伙伴",  // S_G_NEW_COMP
    "农场里没有能换上的伙伴",  // S_G_NEED_COMP
    "%s的%s来做客啦！",  // S_GS_WELCOME
    "再见啦！",  // S_GS_BYE
    "等伙伴一起玩",  // S_GS_WAIT
    "我回来啦！",  // S_GS_BACK
    "我们进了%u个球！",  // S_GS_GOALS
    "我们睡小床，床边亮着灯。",  // S_GS_BEDS
    "我们砌了%u块砖！",  // S_GS_BRICKS
    "合作礼物：%s",  // S_COOP_GIFT_FMT
    "今天的合作礼物领完了",  // S_COOP_GIFT_DONE
    "这里你以前赢过了",  // S_COOP_HAD
    "风景",  // S_VIEW_SCENE
    "院子",  // S_VIEW_YARD
    "生疏",  // S_REL_STRANGER
    "认识",  // S_REL_KNOWN
    "好朋友",  // S_REL_FRIEND
    "形影不离",  // S_REL_CLOSE
    "放下",  // S_NEST_PUT
    "还要等 %u 天",  // S_NEST_DAYS_FMT
    "孵好了！点一下蛋",  // S_NEST_READY
    "已经放了 3 颗蛋",  // S_NEST_FULL
    "没有新的了，先开新地区",  // S_NEST_LOCKED
    "找到 1 颗普通蛋！",  // S_NEST_FOUND
    "少等 1 天",  // S_NEST_POTION
    "这颗蛋今天已经用过了",  // S_NEST_TODAY
    "点我",  // S_NEST_TAP
    "院子里没有蛋",  // S_NEST_NONE
    "给哪颗蛋？",  // S_NEST_WHICH
    "要叫醒它吗？",  // S_NEST_WAKE
    "最后点开的会留下来",  // S_NEST_LAST
    "打开这颗蛋？",  // S_NEST_OPEN
    "没有新的了",  // S_NEST_NONEW
    "送你 3 颗普通蛋！",  // S_NEST_GIFT
    "放进背包了",  // S_NEST_BAG
    "正在孵的蛋",  // S_NEST_ROW
    "新登记！",  // S_HATCH_NEW
    "普通",  // S_RAR_COMMON
    "稀有",  // S_RAR_RARE
    "传说",  // S_RAR_LEGEND
    "宝宝去农场住",  // S_HATCH_FARM
    "农场已经有一只%s",  // S_HATCH_WHY_FMT
    "要回家吗？",  // S_TRIP_HOME_Q
    "路上要走一天",  // S_TRIP_DAY
    "明天早上 7 点到家",  // S_TRIP_TMRW
    "今天早上 7 点到家",  // S_TRIP_TODAY
    "回家",  // S_TRIP_HOME
    "再玩玩",  // S_TRIP_STAY
    "正在回家",  // S_TRIP_GOING
    "继续旅行",  // S_TRIP_KEEP
    "要出发去旅行吗？",  // S_TRIP_GO_Q
    "每天早上 7 点换个新地方",  // S_TRIP_GO_HINT
    "还没有旅行地图",  // S_TRIP_NO_MAPS
    "旅行地图要更新",  // S_TRIP_OLD_MAPS
    "到啦！",  // S_TRIP_HERE
    "到家啦！",  // S_TRIP_BACK
    "晴",  // S_SKY_CLEAR
    "多云",  // S_SKY_CLOUDY
    "有雾",  // S_SKY_FOG
    "下雨",  // S_SKY_RAIN
    "下雪",  // S_SKY_SNOW
    "打雷下雨",  // S_SKY_STORM
    "白天",  // S_SKY_DAY
    "傍晚",  // S_SKY_DUSK
    "夜晚",  // S_SKY_NIGHT
    "清晨",  // S_SKY_DAWN
    "盖上邮戳啦！",  // S_STAMP_NEW
    "这里盖过邮戳啦",  // S_STAMP_HAD
    "地图本",  // S_HUB_MAPBOOK
    "邮戳 %u",  // S_STAMPS_TOTAL_FMT
    "邮戳 %u/%u",  // S_MAP_STAMPS_FMT
    "还未开放",  // S_MAP_LOCKED
    "还没有明信片",  // S_MAP_NO_CARDS
    "点地图：明信片",  // S_MAP_HINT
    "洗翠",  // S_MAP_ZONE5
    "蛋孵好了再换风景",  // S_VIEW_EGGS
    "到家了再换风景",  // S_VIEW_TRIP
    "请插好SD卡",  // S_TRIP_CHECK_SD
    "插好SD卡再重启",  // S_TRIP_RESTART
    "旅行地图 %d/%d",  // S_TRIP_PACKS
    "缺 %s",  // S_TRIP_MISSING
    "%s 要更新",  // S_TRIP_UPDATE
    "没有了",  // S_NONE
    "今天吃够了",  // S_FRUIT_FULL_FARM
    "语音",  // S_VZ_TITLE
    "按住说话",  // S_VZ_HOLD
    "松手结束",  // S_VZ_REC
    "按久一点再松手",  // S_VZ_SHORT
    "点一下再听",  // S_VZ_TAP
    "重录",  // S_VZ_AGAIN
    "寄出",  // S_VZ_SEND
    "听上一条",  // S_VZ_LAST
    "先打开声音",  // S_VZ_MUTE
    "录不了音",  // S_VZ_NOMIC
    "%s的语音",  // S_VZ_FROM_FMT
    // mi nombre y los apodos
    "我：%s", "我的名字：", "给好友起名字：", "存好了，好友会看到", "没存上，再试一次",
    // descanso de los padres
    "休息时间",  // S_PT_TITLE
    "请设家长密码",  // S_PT_CHOOSE
    "再输一次",  // S_PT_AGAIN
    "家长密码",  // S_PT_CODE
    "两次不一样",  // S_PT_MISMATCH
    "密码不对",  // S_PT_WRONG
    "请等一分钟",  // S_PT_WAIT
    "请换一个密码",  // S_PT_OTHER
    "游玩",  // S_PT_PLAY
    "休息",  // S_PT_REST
    "马上休息",  // S_PT_NOW
    "开始",  // S_PT_START
    "关闭",  // S_PT_STOP
    "改密码",  // S_PT_CHG
    "已开始计时",  // S_PT_STARTED
    "已关闭计时",  // S_PT_STOPPED
    "密码已保存",  // S_PT_CODE_OK
    "还能玩 5 分钟",  // S_PT_WARN5
    "还能玩 1 分钟",  // S_PT_WARN1
    "休息时间",  // S_PT_REST_TITLE
    "%u 分钟后回来",  // S_PT_BACK_M_FMT
    "%u小时%u分后回来",  // S_PT_BACK_HM_FMT
    "%u 小时后回来",  // S_PT_BACK_H_FMT
    "可以玩啦!",  // S_PT_DONE
    "%u小时%u分",  // S_PT_HM_FMT
  },
  // Los demas idiomas: nullptr = sin traducir todavia, T() da el ingles.
  // Lo traducido viene de la version de 9 idiomas (antes de 0dce856) donde
  // el ingles no ha cambiado. Latin en CP437 (octal), JA y KO en UTF-8.
  // ---------------- ES ----------------
  {
    "Est\240 evolucionando!",  // S_EVOLVING
    "Nam nam!",  // S_EATING
    "Le gusta!",  // S_LIKES
    "Tiene hambre!",  // S_HUNGRY
    "Necesita un ba\244o!",  // S_NEEDS_BATH
    "Est\240 agotado...",  // S_EXHAUSTED
    "Est\240 triste...",  // S_SAD
    "Est\240 rellenito...",  // S_CHUBBY
    "Es SHINY!!",  // S_IS_SHINY
    "Est\240 feliz",  // S_HAPPY
    "GRACIAS! Te veo en la granja",  // S_FAREWELL
    "Se ha escapado...",  // S_RUNAWAY
    "Adi\242s! Se despide...",  // S_GOODBYE
    "HUEVO",  // S_EGG_HDR
    "Huevo legendario!?",  // S_EGG_LEGEND
    "Huevo raro!",  // S_EGG_RARE
    "Toca el huevo...",  // S_EGG_TOUCH
    "Se mueve!",  // S_EGG_MOVES
    "Est\240 a punto!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Nv.%u",  // S_NAME_FMT
    "Soltar a %s?",  // S_RELEASE_FMT
    "SI",  // S_YES
    "NO",  // S_NO
    "AJUSTES",  // S_SET_TIME
    "arriba: volver",  // S_CLOCK_CANCEL
    "Idioma",  // S_LANG_LABEL
    "MEDALLA!",  // S_MEDAL_BANNER
    "GENIAL!",  // S_GREAT
    "RACHA %u DIAS!",  // S_STREAK_DAYS_FMT
    "RACHA %u  rec %u",  // S_STREAK_FMT
    "VIN",  // S_VIN
    "EDAD %lu d\241as",  // S_INFO_FMT
    "toca el nombre: renombrar",  // S_RENAME_HINT
    "HABILIDAD",  // S_BATTLE
    "FUE",  // S_STAT_ATK
    "RES",  // S_STAT_DEF
    "VEL",  // S_STAT_SPE
    "PES",  // S_STAT_WGT
    "MEDALLAS %d/%d",  // S_MEDALS_FMT
    "toca: volver",  // S_BACK
    "NOMBRE:",  // S_NAME
    "toca: volver",  // S_DETAIL_BACK
    "COM",  // S_BAR_FOOD
    "FEL",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "LIM",  // S_BAR_HYG
    "PROGRESO",  // S_PROGRESS
    "Nv.%u",  // S_LVL_FMT
    "%u min para Nv.%u",  // S_NEXT_LVL_FMT
    "EVOLUCION",  // S_EVO_LABEL
    "Forma final",  // S_FINAL_FORM
    "Listo para evolucionar!",  // S_EVO_READY
    "Sube todo a 40 para evolucionar",  // S_EVO_BLOCKED
    "Evoluciona en %ud %uh",  // S_EVO_IN_FMT
    "Descuidos: %u",  // S_MISTAKES_FMT
    "SON ON",  // S_SND_ON
    "SON OFF",  // S_SND_OFF
    "EVOLUCIONAR",  // S_EVO_TAP
    "%s quiere jubilarse",  // S_FAREWELL_BTN
    "%s se siente abandonado...",  // S_RUNAWAY_BTN
    "Evolucionar?",  // S_EVO_Q
    "Mantener forma",  // S_EVO_KEEP
    "Jubilarse en la granja?",  // S_FAR_Q
    "A la granja",  // S_FAR_GO
    "Quedaros juntos",  // S_FAR_STAY
    "Elige tu inicial",  // S_CHOOSE_STARTER
    "Sin sprites",  // S_NO_SPRITES
    "C\240rgalos en la SD",  // S_LOAD_SPRITES
    "Est\240 enfermo...",  // S_SICK
    "Guardar",  // S_COLLECT
    "Soltar",  // S_RELEASE
    "GRANJA %u",  // S_FARM_FMT
    "Granja vac\241a",  // S_FARM_EMPTY
    "Cambiar",  // S_SWAP
    "Espera a que eclosione",  // S_HATCH_FIRST
    "A la granja!",  // S_TO_FARM
    "Necesita tarjeta SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "TESELIA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "TIENDA  %ld",  // S_SHOP_FMT
    "BOLSA",  // S_BAG
    "CARAMELO",  // S_ITEM_CANDY
    "MEDICINA",  // S_ITEM_MEDICINE
    "POCION FUE",  // S_ITEM_POTION_STR
    "POCION VEL",  // S_ITEM_POTION_SPD
    "AMULETO",  // S_ITEM_SHINY_CHARM
    "HUEVO",  // S_ITEM_EGG_COMMON
    "HUEVO RARO",  // S_ITEM_EGG_RARE
    "HUEVO LEYENDA",  // S_ITEM_EGG_LEGEND
    "Comprado!",  // S_BOUGHT
    "Faltan puntos",  // S_NO_POINTS
    "No quedan - tienda",  // S_NONE_LEFT
    "Hecho!",  // S_USED
    "Ya est\240 al m\240ximo",  // S_MAXED
    "Est\240 sano",  // S_NOT_SICK
    "Va al pr\242ximo huevo",  // S_CHARM_AUTO
    "Sin compa\244ero",  // S_NO_PARTNER
    "Elige un huevo",  // S_PICK_EGG
    "TIENDA",  // S_GO_SHOP
    "%u juegos %u ganados",  // S_REPORT_FMT
    "+%ld puntos",  // S_REPORT_PTS_FMT
    "Nuevo r\202cord!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "M\242vil: conecta a TamaPoke",  // S_WIFI_HINT1
    "abre 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi guardado",  // S_WIFI_SAVED
    "Cargando ajedrez...",  // S_SYNCING
    "Sincro fallida",  // S_SYNC_FAIL
    "Feliz A\244o Nuevo!",  // S_HOL_NEWYEAR
    "Feliz A\244o Nuevo Lunar!",  // S_HOL_CNY
    "Fiesta de Faroles!",  // S_HOL_LANTERN
    "Feliz San Valent\241n!",  // S_HOL_VALENTINE
    "Felices Pascuas!",  // S_HOL_EASTER
    "Feliz D\241a de la Madre!",  // S_HOL_MOTHER
    "Fiesta del Barco Drag\242n!",  // S_HOL_DRAGONBOAT
    "Feliz D\241a del Padre!",  // S_HOL_FATHER
    "Feliz D\241a de Canad\240!",  // S_HOL_CANADA
    "Fiesta del Medio Oto\244o!",  // S_HOL_MIDAUTUMN
    "Acci\242n de Gracias!",  // S_HOL_THANKSGIVING
    "Feliz Halloween!",  // S_HOL_HALLOWEEN
    "Feliz Navidad!",  // S_HOL_CHRISTMAS
    "Feliz cumplea\244os, %s!",  // S_HOL_BIRTHDAY
    "DEX %s COMPLETA",  // S_REGION_DONE_FMT
    "+%d pts  Huevo shiny!",  // S_REGION_REWARD_FMT
    "LEYENDA SHINY",  // S_ITEM_EGG_REGION
    "Adora la lluvia!",  // S_WX_LIKE_RAIN
    "Odia la lluvia...",  // S_WX_HATE_RAIN
    "Nieve! Yupi!",  // S_WX_LIKE_SNOW
    "Brr... qu\202 fr\241o",  // S_WX_COLD
    "Qu\202 solecito!",  // S_WX_LIKE_SUN
    "PASOS HOY %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "A\243n sin recuerdos",  // S_ALBUM_EMPTY
    "Se jubil\242 en la granja",  // S_END_FAREWELL
    "Se escap\242",  // S_END_RUNAWAY
    "Liberado",  // S_END_RELEASE
    "A la granja",  // S_END_FARM
    "Tranquilo",  // S_NAT_EASY
    "Glot\242n",  // S_NAT_GLUTTON
    "Juguet\242n",  // S_NAT_PLAYFUL
    "Limpio",  // S_NAT_TIDY
    "Gandul",  // S_NAT_LAZY
    "Buenos d\241as!",  // S_SAY_MORNING
    "Tengo sue\244o...",  // S_SAY_NIGHT
    "Quiero una baya...",  // S_SAY_HUNGRY
    "Un ba\244ito?",  // S_SAY_DIRTY
    "Juega conmigo!",  // S_SAY_BORED
    "Qu\202 cansado...",  // S_SAY_TIRED
    "Ganaste %u partidas!",  // S_SAY_CHESS_WIN_FMT
    "Buenas partidas ayer!",  // S_SAY_CHESS_PLAYED
    "Te quiero, %s!",  // S_SAY_LOVE
    "Hola!",  // S_SAY_HI
    "Me ruge la tripa",  // S_SAY_GLUTTON
    "A jugar!",  // S_SAY_PLAYFUL
    "Me gusta ir limpio",  // S_SAY_TIDY
    "Cinco minutitos m\240s",  // S_SAY_LAZY
    "Qu\202 d\241a tan bonito",  // S_SAY_EASY
    "Lazo",  // S_ACC_BOW
    "Flor",  // S_ACC_FLOWER
    "Gorra",  // S_ACC_CAP
    "Gorro bruja",  // S_ACC_WITCH
    "Chistera",  // S_ACC_TOPHAT
    "Corona",  // S_ACC_CROWN
    "ACCESORIOS",  // S_ACCESSORIES
    "TUYO",  // S_OWNED
    "PUESTO",  // S_WEARING
    "Puesto!",  // S_PUT_ON
    "Quitado",  // S_TAKE_OFF
    "%s vino de visita!",  // S_VISIT_FMT
    "A\243n sin copia",  // S_NO_BACKUP
    "Restaurar la copia?",  // S_RESTORE_Q
    "Restaurando...",  // S_RESTORING
    "Qu\202 gustito~",  // S_SAY_STROKE
    "COSECHA GRANJA!",  // S_HARVEST
    "+%u pts",  // S_HARVEST_PTS_FMT
    "Jeje~",  // S_SAY_HEAD
    "Jijiji!",  // S_SAY_BELLY
    "Jaja, qu\202 cosquillas!",  // S_SAY_TICKLE
    "Eh, para ya!",  // S_SAY_ANNOYED
    "Yujuuu!",  // S_SAY_SPIN
    "Qu\202 rico!",  // S_SAY_YUM
    "Qu\202 guay!",  // S_SAY_FUN
    "*se estira*",  // S_SAY_STRETCH
    "Tom\202 mi medicina!",  // S_SAY_SELFMED
    "POCION HUEVO",  // S_ITEM_POTION_HATCH
    "No hace falta",  // S_CANT_USE
    "BLOQUEADA",  // S_REGION_LOCKED
    "Registra cada Pok\202mon de huevo de",  // S_UNLOCK_HINT
    "NUEVA REGION!",  // S_REGION_UNLOCK
    "gasta %u%% menos energ\241a",  // S_FX_STA_FMT
    "pierde %u%% menos \240nimo",  // S_FX_VIT_FMT
    "enferma %u%% menos",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DOM",  // S_WD_0
    "LUN",  // S_WD_1
    "MAR",  // S_WD_2
    "MI\220",  // S_WD_3
    "JUE",  // S_WD_4
    "VIE",  // S_WD_5
    "SAB",  // S_WD_6
    "DATOS",  // S_STATS
    "Criados",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Reg. abiertas",  // S_ST_UNLOCKED
    "Reg. completas",  // S_ST_DONE
    "Mejor racha",  // S_ST_STREAK
    "Medallas",  // S_ST_MEDALS
    "Pasos",  // S_ST_STEPS
    "Puntos ajedrez",  // S_ST_CHESS
    "Granja",  // S_ST_FARM
    "toca: abrir",  // S_TAP_OPEN
    "SINCRO",  // S_SYNC_NOW
    "No hay partidas",  // S_SYNC_NONE
    "y tu nombre de chess.com",  // S_WIFI_HINT3
    "Pon tu nombre chess.com en WI-FI",  // S_NEED_CHESS
    "10.000 pasos! +10 pts",  // S_SAY_STEP_BONUS
    "ACTIVIDADES",  // S_HUB_TITLE
    "TORNEO",  // S_HUB_SPORTS
    "Gana una megapiedra",  // S_HUB_SPORTS_HINT
    "Dormido...",  // S_ASLEEP
    "derecha: volver",  // S_SWIPE_R_BACK
    "MEGAPIEDRA",  // S_ITEM_MEGA_STONE
    "MEGA-%s%s",  // S_MEGA_NAME_FMT
    "Sin forma Mega",  // S_MEGA_NO_FORM
    "Ya es Mega",  // S_MEGA_ALREADY
    "MEGAEVOLUCION!",  // S_SAY_MEGA
    "Otra vez normal",  // S_SAY_MEGA_END
    "100m LISOS",  // S_EV_SPRINT
    "VALLAS",  // S_EV_HURDLES
    "50m NADO",  // S_EV_SWIM
    "SALTO LARGO",  // S_EV_LONGJUMP
    "SALTO ALTO",  // S_EV_HIGHJUMP
    "Pura velocidad",  // S_HOW_SPRINT
    "Velocidad y salto",  // S_HOW_HURDLES
    "Velocidad y aguante",  // S_HOW_SWIM
    "Fuerza y velocidad",  // S_HOW_LONGJUMP
    "Pura fuerza",  // S_HOW_HIGHJUMP
    "toca: empezar",  // S_TAP_START
    "YA!",  // S_GO
    "ORO!",  // S_GOLD
    "PLATA",  // S_SILVER
    "BRONCE",  // S_BRONZE
    "Megapiedra ganada!",  // S_GOT_STONE
    "Piedra de hoy ya ganada",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s y %s",  // S_VS_FMT
    "Muy cansado",  // S_TOO_TIRED
    "TU",  // S_YOU
    "Bonus: El\202ctrico, Lucha",  // S_BONUS_SPRINT
    "Bonus: Lucha, Bicho",  // S_BONUS_HURDLES
    "Bonus: Agua, Hielo",  // S_BONUS_SWIM
    "Bonus: Lucha, Volador",  // S_BONUS_LONGJUMP
    "Bonus: Volador, Ps\241quico",  // S_BONUS_HIGHJUMP
    "T\243 +%u%%",  // S_BONUS_UP_FMT
    "T\243 -%u%%",  // S_BONUS_DOWN_FMT
    "En la hierba: ",  // S_GRASS_FOUND
    "C\242digo pasos m\242vil",  // S_ST_PHONE
    "PESAS",  // S_EV_LIFT
    "ESCALADA",  // S_EV_CLIMB
    "TRAMPOLIN",  // S_EV_DIVE
    "PATINAJE",  // S_EV_SKATE
    "ANTORCHA",  // S_EV_TORCH
    "CROSS",  // S_EV_TRAIL
    "Pura fuerza",  // S_HOW_LIFT
    "Fuerza y velocidad",  // S_HOW_CLIMB
    "Pura t\202cnica",  // S_HOW_DIVE
    "Pura velocidad",  // S_HOW_SKATE
    "Puro aguante",  // S_HOW_TORCH
    "Un poco de todo",  // S_HOW_TRAIL
    "Bonus: Lucha, Acero, Roca",  // S_BONUS_LIFT
    "Bonus: Roca, Tierra, Bicho",  // S_BONUS_CLIMB
    "Bonus: Agua, Ps\241quico, Volador",  // S_BONUS_DIVE
    "Bonus: Hielo, Hada",  // S_BONUS_SKATE
    "Bonus: Fuego, Drag\242n",  // S_BONUS_TORCH
    "Bonus: Siniestro/Fantasma/Veneno",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pts",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "LIDERES",  // S_GYMS
    "LIDERES %s",  // S_GYMS_TITLE_FMT
    "Medallas %u/8",  // S_BADGES_FMT
    "LIGA",  // S_LEAGUE
    "CAMPEON",  // S_CHAMPION
    "desliza: regiones",  // S_GYMS_HINT
    "Gana antes las 8 medallas",  // S_LEAGUE_LOCKED
    "Ya lo intentaste hoy",  // S_GYM_TRIED
    "Gana la medalla anterior",  // S_GYM_NEED_BADGE
    "Necesitas 2 en granja",  // S_NEED_FARM2
    "Alto Mando",  // S_ELITE
    "Campe\242n",  // S_CHAMP_ROLE
    "RETAR",  // S_CHALLENGE
    "REVANCHA",  // S_REMATCH
    "ELIGE 2",  // S_PICK_TWO
    "SEGUIR",  // S_NEXT
    "EQUIPO",  // S_LINEUP
    "Toca el tuyo y cambia",  // S_LINEUP_HINT
    "EMPEZAR",  // S_START
    "%s  Ronda %u/3",  // S_ROUND_FMT
    "Has ganado!",  // S_ROUND_WON
    "Has perdido",  // S_ROUND_LOST
    "toca: seguir",  // S_TAP_NEXT
    "Ganaste: %s!",  // S_GOT_BADGE_FMT
    "Adem\240s: %s",  // S_ALSO_GOT_FMT
    "Perdiste. Vuelve ma\244ana",  // S_GYM_LOST
    "CAMPEON!",  // S_LEAGUE_WON
    "Fin de la Liga. Vuelve ma\244ana",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Fuego",  // S_TY_FIRE
    "Agua",  // S_TY_WATER
    "Planta",  // S_TY_GRASS
    "El\202ctrico",  // S_TY_ELECTRIC
    "Hielo",  // S_TY_ICE
    "Lucha",  // S_TY_FIGHTING
    "Veneno",  // S_TY_POISON
    "Tierra",  // S_TY_GROUND
    "Volador",  // S_TY_FLYING
    "Ps\241quico",  // S_TY_PSYCHIC
    "Bicho",  // S_TY_BUG
    "Roca",  // S_TY_ROCK
    "Fantasma",  // S_TY_GHOST
    "Drag\242n",  // S_TY_DRAGON
    "Sinies.",  // S_TY_DARK
    "Acero",  // S_TY_STEEL
    "Hada",  // S_TY_FAIRY
    "%u medallas",  // S_BADGES_TOTAL_FMT
    "JUEGOS",  // S_HUB_FUN
    "Pesca, planta, cava",  // S_HUB_FUN_HINT
    "JUEGOS  %ld",  // S_FUN_TITLE_FMT
    "HUERTO",  // S_FUN_GARDEN
    "PESCA",  // S_FUN_FISH
    "MINA",  // S_FUN_MINE
    "TESORO",  // S_FUN_QUEST
    "Planta Bicho Tierra Veneno Hada",  // S_NEED_GARDEN
    "Necesita Agua Hielo Drag\242n",  // S_NEED_FISH
    "Necesita Roca Acero Lucha Fuego",  // S_NEED_MINE
    "Normal Vol El\202c Ps\241q Fantasma Sinies.",  // S_NEED_QUEST
    "%u pueden ir",  // S_FUN_WHO_FMT
    "%u pts",  // S_PTS_COST_FMT
    "Ajedrez: doble suerte!",  // S_LUCK_WON
    "Ajedrez jugado: +1 premio",  // S_LUCK_PLAYED
    "El ajedrez da suerte",  // S_LUCK_NONE
    "QUI\220N VA?",  // S_WHO_GOES
    "Buscando tesoros",  // S_AWAY
    "Faltan %u min",  // S_MIN_LEFT_FMT
    "Faltan %u h",  // S_HOURS_LEFT_FMT
    "%u listos",  // S_RIPE_FMT
    "Volvi\242! Recoge",  // S_QUEST_BACK
    "PLANTAR",  // S_PLANT
    "REGAR",  // S_WATER
    "COSECHA",  // S_REAP
    "Regado",  // S_WATERED
    "Maduro!",  // S_RIPE
    "Reloj sin ajustar",  // S_TIME_UNSET
    "LANZAR",  // S_CAST
    "Espera que pique...",  // S_WAIT_BITE
    "Ya! Toca!",  // S_BITE
    "Buena pesca!",  // S_GREAT_CATCH
    "Solo uno peque\244o",  // S_SMALL_CATCH
    "CAVAR",  // S_DIG
    "Toca la roca!",  // S_TAP_ROCK
    "SALIR",  // S_GO_OUT
    "Vuelve en 1 hora",  // S_BACK_IN_HOUR
    "RECOGER",  // S_CLAIM
    "Ya hay alguien fuera",  // S_QUEST_BUSY
    "Obtienes",  // S_LOOT
    "FRUTA FUE",  // S_ITEM_FRUIT_STA
    "FRUTA RES",  // S_ITEM_FRUIT_RES
    "FRUTA VEL",  // S_ITEM_FRUIT_VIT
    "FRUTA DORADA",  // S_ITEM_FRUIT_GOLD
    "PEZ",  // S_ITEM_FISH
    "PERLA",  // S_ITEM_PEARL
    "MEGAFRAGMENTO",  // S_ITEM_SHARD
    "HUEVO AGUA",  // S_ITEM_EGG_WATER
    "HUEVO FOSIL",  // S_ITEM_EGG_FOSSIL
    "Lleno por hoy: solo merienda",  // S_FRUIT_FULL
    "10 fragmentos = 1 megapiedra",  // S_SHARD_AUTO
    "FUE +3",  // S_FRUIT_STA_UP
    "RES +3",  // S_FRUIT_RES_UP
    "VEL +3",  // S_FRUIT_VIT_UP
    "Todo +3, qu\202 feliz!",  // S_FRUIT_GOLD_UP
    "Qu\202 feliz!",  // S_PEARL_HAPPY
    "Nam, qu\202 lleno!",  // S_FISH_YUM
    "GRANJA",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RESTAURAR",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Bueno en: %s, %s",  // S_GOOD_AT_FMT
    "PS %u  ATQ %u  DEF %u  VEL %u",  // S_BASE_FMT
    "FUE %u  RES %u  VEL %u",  // S_TRAIN_FMT
    "Prueba otros compa\244eros,",  // S_GYM_TIP1
    "o entrena con frutas",  // S_GYM_TIP2
    "Medallas",  // S_ST_BADGES
    "T\241tulos de Liga",  // S_ST_CHAMP
    "Hallazgos",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Comprar: %u pts?",  // S_BUY_FOR_FMT
    "Gastar %u pts?",  // S_SPEND_Q_FMT
    "PUNTOS  %ld",  // S_BOOK_FMT
    "Esta semana",  // S_THIS_WEEK
    "Ajedrez +%u (gan\242 %u)",  // S_BOOK_CHESS_FMT
    "Pasos +%u  Otros +%u",  // S_BOOK_IN_FMT
    "Tienda -%u Juegos -%u",  // S_BOOK_OUT_FMT
    "Semana pasada: +%u  -%u",  // S_BOOK_LAST_FMT
    "Casi todo vino del ajedrez!",  // S_BOOK_CHESS_TOP
    "Juega al ajedrez y gana m\240s",  // S_BOOK_MORE_CHESS
    "TU SEMANA",  // S_WEEK_BANNER
    "Ajedrez +%u, gastado %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "%u min hoy, +%u pts",  // S_HOCKEY_FMT
    "%u min hoy (ya al m\240ximo)",  // S_HOCKEY_MAX_FMT
    "AMIGOS",  // S_HUB_LINK
    "Junta los TamaPoke",  // S_HUB_LINK_HINT
    "Buscando amigos...",  // S_LINK_WAITING
    "A\243n no hay nadie",  // S_LINK_NOBODY
    "Toca: ser amigos",  // S_LINK_TAP
    "Amigo, conectado",  // S_LINK_FRIEND_OK
    "Amigo",  // S_LINK_FRIEND
    "Reconectar",  // S_LINK_REPAIR
    "Muy lejos",  // S_LINK_FAR
    "Debe actualizar",  // S_LINK_UPDATE
    "Due\244o de %s",  // S_LINK_ASK_FMT
    "Ser amigos?",  // S_LINK_ASK2
    "quiere ser tu amigo",  // S_LINK_ASKED2
    "Esperando un SI...",  // S_LINK_WAIT_YES
    "Igual en los dos?",  // S_LINK_CODE_HINT
    "Ya eres amigo de %s!",  // S_LINK_DONE_FMT
    "No sali\242, prueba otra vez",  // S_LINK_FAIL
    "Dijo que no",  // S_LINK_SAID_NO
    "Reconectar?",  // S_LINK_REPAIR_Q
    "Lista de amigos llena",  // S_LINK_FULL
    "JUGAR",  // S_FR_PLAY
    "Saltad juntos",  // S_FR_PLAY_SUB
    "REGALO",  // S_FR_GIFT
    "De tu bolsa",  // S_FR_GIFT_SUB
    "CARRERA",  // S_FR_RACE
    "Pruebas del torneo",  // S_FR_RACE_SUB
    "LIDER",  // S_FR_GYM
    "T\243 2 + amigo 1",  // S_FR_GYM_SUB
    "FOTOS",  // S_FR_PHOTO
    "Llevas %u",  // S_FR_PHOTO_SUB_FMT
    "Amigo debe actualizar",  // S_FR_OLD
    "Tocad cada uno su Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Ch\242cala!",  // S_FR_HIFIVE
    "Elige regalo",  // S_FR_GIFT_PICK
    "Tu bolsa est\240 vac\241a",  // S_FR_GIFT_EMPTY
    "Regalarlo?",  // S_FR_GIFT_Q
    "Esperando al otro...",  // S_FR_GIFT_WAIT
    "%s te manda",  // S_FR_GIFT_IN_FMT
    "%s. Lo aceptas?",  // S_FR_GIFT_IN2_FMT
    "Regalo entregado!",  // S_FR_GIFT_SENT
    "No aceptado: vuelve a tu bolsa",  // S_FR_GIFT_BACK
    "Tienes %s!",  // S_FR_GIFT_GOT_FMT
    "%s quiere competir",  // S_FR_RACE_IN_FMT
    "%s va al gimnasio",  // S_FR_GYM_IN_FMT
    "%s - vamos?",  // S_FR_GO_Q_FMT
    "Esperando a tu amigo...",  // S_FR_WAIT_FRIEND
    "Tu amigo est\240 ocupado",  // S_FR_BUSY
    "Su Pok\202mon no puede ir ahora",  // S_FR_CANT
    "Tu amigo se ha ido",  // S_FR_GONE
    "Elige 1 de la granja",  // S_PICK_ONE
    "Ganamos juntos!",  // S_FR_WON
    "Esta vez no",  // S_FR_LOST
    "A\243n no hay fotos",  // S_FR_NO_PHOTOS
    "Corred!",  // S_FR_RUN
    "Atrapa!",  // S_FR_CATCH
    "Bailad!",  // S_FR_DANCE
    "QUEDAR",  // S_LINK_TITLE
    "Quedar y correo",  // S_HUB_FRIENDS_SUB
    "Visita/postal/regalo",  // S_ML_READY
    "Antes quedad una vez",  // S_ML_NEED_MEET
    "A\243n no hay amigos",  // S_ML_NO_FRIENDS
    "SINCRONIZAR",  // S_ML_SYNC
    "Sincro en breve",  // S_ML_SYNCING
    "VISITAR",  // S_ML_VISIT
    "Env\241a a tu compa\244ero",  // S_ML_VISIT_SUB
    "POSTAL",  // S_ML_CARD
    "Un mensajero la lleva",  // S_ML_CARD_SUB
    "REGALO",  // S_ML_GIFT
    "%u en camino",  // S_ML_ONWAY_FMT
    "Elige un mensajero",  // S_ML_PICK_MSGR
    "Qu\202 le dices?",  // S_ML_PICK_PHRASE
    "Elige un dibujo",  // S_ML_PICK_STICKER
    "%s hace el env\241o",  // S_ML_CARRIES_FMT
    "Enviar?",  // S_ML_SEND_Q
    "Visita a %s?",  // S_ML_VISIT_Q_FMT
    "Enviado! Llega en la pr\242xima sincro",  // S_ML_SENT
    "Mucho correo, espera un poco",  // S_ML_FULL
    "Hoy no m\240s visitas",  // S_ML_LIMIT
    "De %s:",  // S_ML_FROM_CARD_FMT
    "%s te manda:",  // S_ML_FROM_GIFT_FMT
    "%s manda a %s a verte!",  // S_ML_VISITED_FMT
    "Un regalo volvi\242 a tu bolsa",  // S_ML_BACK
    "Toca: abrir",  // S_ML_TAP
    "Hola!",  // S_PH_HELLO
    "Te extra\244o!",  // S_PH_MISS
    "A jugar!",  // S_PH_PLAY
    "Hasta ma\244ana!",  // S_PH_TOMORROW
    "Buenos d\241as!",  // S_PH_MORNING
    "Dulces sue\244os!",  // S_PH_DREAMS
    "Gracias!",  // S_PH_THANKS
    "T\243 puedes!",  // S_PH_CHEER
    "Feliz cumplea\244os!",  // S_PH_BIRTHDAY
    "Hoy fue genial!",  // S_PH_HAPPY
    "Hoy gan\202 al ajedrez!",  // S_PH_CHESS
    "Mi Pok\202mon evolucion\242!",  // S_PH_EVOLVED
    "COPIA",  // S_BACKUP
    "GUARDAR",  // S_BK_SAVE
    "Guardar copia nueva?",  // S_BK_SAVE_Q
    "Copia guardada",  // S_BK_SAVED
    "Copia fallida",  // S_BK_FAIL
    "PREMIO",  // S_REWARD_BANNER
    "+%u pts (%u hoy)",  // S_REWARD_FMT
    "Hockey +%u  Premio +%u",  // S_BOOK_EXTRA_FMT
    "Dormido no puede evolucionar",  // S_EVO_ASLEEP
    "Su evoluci\242n est\240 en la granja",  // S_EVO_FARM
    "Ciudad guardada",  // S_PLACE_OK
    "Ciudad no hallada",  // S_PLACE_BAD
    "POCION RES",  // S_ITEM_POTION_END
    "ALTO",  // S_VOL_HIGH
    "MEDIO",  // S_VOL_MED
    "BAJO",  // S_VOL_LOW
    "%uh %umin para Nv.%u",  // S_NEXT_LVL_H_FMT
    "Pon antes el WI-FI",  // S_ML_NO_WIFI
    "Registra 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
    "MENTA",  // S_ITEM_MINT
    "Ya hay uno en la granja",  // S_FARM_HAS_ONE
    "CAMBIAR",  // S_FR_TRADE
    "Cambia un Pok\202mon",  // S_FR_TRADE_SUB
    "%s quiere cambiar:",  // S_FR_TRADE_IN_FMT
    "Cambiar!",  // S_FR_TRADE_GO
    "Ya tienes a %s!",  // S_FR_TRADE_GOT_FMT
    "Esta vez no hubo cambio",  // S_FR_TRADE_NO
    "%s ya tiene uno",  // S_FR_TRADE_HAS_FMT
    "Elige otro distinto",  // S_FR_TRADE_SAME
    "CARAMELO SHINY",  // S_ITEM_SHINY_CANDY
    "%s ya es shiny!",  // S_SHINY_NOW_FMT
    "No tiene colores shiny",  // S_NO_SHINY_ART
    "Invitar a casa",  // S_G_INVITE
    "Puedes invitar",  // S_G_READY
    "%s: hasta %u:00",  // S_G_WAIT_FMT
    "Esperando a %s",  // S_G_LATE_FMT
    "%s de visita",  // S_G_STAYING_FMT
    "%s: otro d\241a",  // S_G_DECLINED_FMT
    "Otra vez en %u h",  // S_G_AGAIN_FMT
    "%s va en camino",  // S_G_TRAVEL_FMT
    "%s: quedan %u h",  // S_G_AT_FMT
    "%s est\240 con %s",  // S_G_AWAY_FMT
    "Un d\241a entero",  // S_G_STAY
    "Una pijamada",  // S_G_NIGHT
    "Un d\241a de trabajo",  // S_G_WORK
    "Vuelve hoy, %u:00",  // S_G_TODAY_FMT
    "Vuelve ma\244ana, %u:00",  // S_G_TOMORROW_FMT
    "Vuelve en dos d\241as a las %u:00",  // S_G_LATER_FMT
    "Desde las %u:00",  // S_G_FROM_FMT
    "\250Invitar a %s?",  // S_G_ASK_FMT
    "\255%s invita a tu Pok\202mon!",  // S_G_INVITED_FMT
    "Elegir uno",  // S_G_PICK
    "Otro d\241a",  // S_G_NEXT_TIME
    "\250%s con %s?",  // S_G_GO_FMT
    "Elige otro compa\244ero",  // S_G_NEW_COMP
    "Falta uno en la granja",  // S_G_NEED_COMP
    "\255De %s viene %s de visita!",  // S_GS_WELCOME
    "\255Adi\242s!",  // S_GS_BYE
    "Espero a un amigo para jugar",  // S_GS_WAIT
    "\255Ya volv\241!",  // S_GS_BACK
    "\255Marcamos %u goles!",  // S_GS_GOALS
    "Dormimos en camitas con luz.",  // S_GS_BEDS
    "\255Pusimos %u ladrillos!",  // S_GS_BRICKS
    "Regalo de equipo: %s",  // S_COOP_GIFT_FMT
    "Hoy no hay m\240s regalos",  // S_COOP_GIFT_DONE
    "Aqu\241 ya ganaste antes",  // S_COOP_HAD
    "VISTA",  // S_VIEW_SCENE
    "PATIO",  // S_VIEW_YARD
    "Nuevos",  // S_REL_STRANGER
    "Conocidos",  // S_REL_KNOWN
    "Buenos amigos",  // S_REL_FRIEND
    "Inseparables",  // S_REL_CLOSE
    "PONERLO AQUI",  // S_NEST_PUT
    "D\241as que faltan: %u",  // S_NEST_DAYS_FMT
    "\255Listo! Toca el huevo",  // S_NEST_READY
    "Ya hay 3 huevos puestos",  // S_NEST_FULL
    "Primero abre otra regi\242n",  // S_NEST_LOCKED
    "\255Has encontrado un huevo!",  // S_NEST_FOUND
    "Un d\241a menos de espera",  // S_NEST_POTION
    "Una al d\241a por huevo",  // S_NEST_TODAY
    "T\242came",  // S_NEST_TAP
    "No hay huevos puestos",  // S_NEST_NONE
    "\250Qu\202 huevo?",  // S_NEST_WHICH
    "\250Lo despertamos?",  // S_NEST_WAKE
    "Se queda el \243ltimo",  // S_NEST_LAST
    "\250Abrir este huevo?",  // S_NEST_OPEN
    "Sin nuevos",  // S_NEST_NONEW
    "\2553 huevos para ti!",  // S_NEST_GIFT
    "En tu bolsa",  // S_NEST_BAG
    "Huevos esperando",  // S_NEST_ROW
    "\255NUEVO!",  // S_HATCH_NEW
    "Com\243n",  // S_RAR_COMMON
    "Raro",  // S_RAR_RARE
    "Legendario",  // S_RAR_LEGEND
    "El beb\202 va a la granja",  // S_HATCH_FARM
    "Ya hay %s all\241",  // S_HATCH_WHY_FMT
    "\250Volver a casa?",  // S_TRIP_HOME_Q
    "Es un d\241a de camino",  // S_TRIP_DAY
    "En casa ma\244ana a las 7",  // S_TRIP_TMRW
    "En casa hoy a las 7",  // S_TRIP_TODAY
    "A CASA",  // S_TRIP_HOME
    "OTRO RATO",  // S_TRIP_STAY
    "De camino a casa",  // S_TRIP_GOING
    "VIAJAR MAS",  // S_TRIP_KEEP
    "\250Salimos de viaje?",  // S_TRIP_GO_Q
    "Un sitio nuevo cada d\241a",  // S_TRIP_GO_HINT
    "Faltan los mapas",  // S_TRIP_NO_MAPS
    "Hay que cambiar los mapas",  // S_TRIP_OLD_MAPS
    "\255Ya llegamos!",  // S_TRIP_HERE
    "\255En casa otra vez!",  // S_TRIP_BACK
    "Despejado",  // S_SKY_CLEAR
    "Nublado",  // S_SKY_CLOUDY
    "Niebla",  // S_SKY_FOG
    "Lluvia",  // S_SKY_RAIN
    "Nieve",  // S_SKY_SNOW
    "Tormenta",  // S_SKY_STORM
    "D\241a",  // S_SKY_DAY
    "Atardecer",  // S_SKY_DUSK
    "Noche",  // S_SKY_NIGHT
    "Amanecer",  // S_SKY_DAWN
    "\255Sello nuevo!",  // S_STAMP_NEW
    "Ya tienes este sello",  // S_STAMP_HAD
    "MAPAS",  // S_HUB_MAPBOOK
    "Sellos %u",  // S_STAMPS_TOTAL_FMT
    "Sellos %u/%u",  // S_MAP_STAMPS_FMT
    "A\243n no abierta",  // S_MAP_LOCKED
    "A\243n sin postales",  // S_MAP_NO_CARDS
    "toca: postales",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "VISTA al abrirse el huevo",  // S_VIEW_EGGS
    "VISTA al volver a casa",  // S_VIEW_TRIP
    "Revisa la tarjeta SD",  // S_TRIP_CHECK_SD
    "Pon la SD y reinicia",  // S_TRIP_RESTART
    "Mapas de viaje %d/%d",  // S_TRIP_PACKS
    "falta %s",  // S_TRIP_MISSING
    "cambiar %s",  // S_TRIP_UPDATE
    "No quedan",  // S_NONE
    "Lleno por hoy",  // S_FRUIT_FULL_FARM
    "VOZ",  // S_VZ_TITLE
    "Mant\202n y habla",  // S_VZ_HOLD
    "Suelta para acabar",  // S_VZ_REC
    "Mant\202n m\240s rato",  // S_VZ_SHORT
    "Toca para o\241rlo",  // S_VZ_TAP
    "Repetir",  // S_VZ_AGAIN
    "Enviar",  // S_VZ_SEND
    "Mensaje anterior",  // S_VZ_LAST
    "Activa el sonido",  // S_VZ_MUTE
    "Falla el micr\242fono",  // S_VZ_NOMIC
    "Voz de %s",  // S_VZ_FROM_FMT
    "Yo: %s",  // S_ME_FMT
    "MI NOMBRE:",  // S_MY_NAME
    "APODO:",  // S_NICK
    "Guardado! Lo ver\240n",  // S_NAME_SAVED
    "No se pudo guardar",  // S_NAME_FAIL
    "Tiempo de juego",  // S_PT_TITLE
    "Elige clave de padres",  // S_PT_CHOOSE
    "Escr\241bela otra vez",  // S_PT_AGAIN
    "Clave de padres",  // S_PT_CODE
    "No coinciden",  // S_PT_MISMATCH
    "Clave incorrecta",  // S_PT_WRONG
    "Espera un minuto",  // S_PT_WAIT
    "Elige otra clave",  // S_PT_OTHER
    "Jugar",  // S_PT_PLAY
    "Descanso",  // S_PT_REST
    "Descansar ya",  // S_PT_NOW
    "EMPEZAR",  // S_PT_START
    "PARAR",  // S_PT_STOP
    "Cambiar clave",  // S_PT_CHG
    "Tiempo en marcha",  // S_PT_STARTED
    "Tiempo parado",  // S_PT_STOPPED
    "Clave guardada",  // S_PT_CODE_OK
    "Quedan 5 minutos",  // S_PT_WARN5
    "Queda 1 minuto",  // S_PT_WARN1
    "Hora de descansar",  // S_PT_REST_TITLE
    "Vuelve en %u min",  // S_PT_BACK_M_FMT
    "Vuelve en %uh %um",  // S_PT_BACK_HM_FMT
    "Vuelve en %u h",  // S_PT_BACK_H_FMT
    "A jugar!",  // S_PT_DONE
    "%uh %um",  // S_PT_HM_FMT
  },
  // ---------------- FR ----------------
  {
    "Il \202volue!",  // S_EVOLVING
    "Miam miam!",  // S_EATING
    "Il aime \207a!",  // S_LIKES
    "Il a faim!",  // S_HUNGRY
    "Besoin d'un bain!",  // S_NEEDS_BATH
    "\220puis\202...",  // S_EXHAUSTED
    "Triste...",  // S_SAD
    "Un peu rond...",  // S_CHUBBY
    "C'est SHINY!!",  // S_IS_SHINY
    "Il est content",  // S_HAPPY
    "MERCI! On se voit \205 la ferme",  // S_FAREWELL
    "Il s'est enfui...",  // S_RUNAWAY
    "Au revoir!",  // S_GOODBYE
    "OEUF",  // S_EGG_HDR
    "Oeuf l\202gendaire!?",  // S_EGG_LEGEND
    "Oeuf rare!",  // S_EGG_RARE
    "Touche l'oeuf...",  // S_EGG_TOUCH
    "Il bouge!",  // S_EGG_MOVES
    "Presque l\205!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Niv.%u",  // S_NAME_FMT
    "Rel\203cher %s?",  // S_RELEASE_FMT
    "OUI",  // S_YES
    "NON",  // S_NO
    "R\220GLAGES",  // S_SET_TIME
    "haut: retour",  // S_CLOCK_CANCEL
    "Langue",  // S_LANG_LABEL
    "M\220DAILLE!",  // S_MEDAL_BANNER
    "SUPER!",  // S_GREAT
    "S\220RIE %u JOURS!",  // S_STREAK_DAYS_FMT
    "S\220RIE %u  rec %u",  // S_STREAK_FMT
    "LIEN",  // S_VIN
    "AGE %lu jours",  // S_INFO_FMT
    "touche le nom: renommer",  // S_RENAME_HINT
    "APTITUDES",  // S_BATTLE
    "FOR",  // S_STAT_ATK
    "END",  // S_STAT_DEF
    "VIT",  // S_STAT_SPE
    "PDS",  // S_STAT_WGT
    "M\220DAILLES %d/%d",  // S_MEDALS_FMT
    "touche: retour",  // S_BACK
    "NOM:",  // S_NAME
    "tape: retour",  // S_DETAIL_BACK
    "NOUR",  // S_BAR_FOOD
    "JOIE",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "HYG",  // S_BAR_HYG
    "PROGRES",  // S_PROGRESS
    "Niv.%u",  // S_LVL_FMT
    "%u min pour Niv.%u",  // S_NEXT_LVL_FMT
    "\220VOLUTION",  // S_EVO_LABEL
    "Forme finale",  // S_FINAL_FORM
    "Pr\210t \205 \202voluer!",  // S_EVO_READY
    "Tout \205 40 pour \202voluer",  // S_EVO_BLOCKED
    "\220volue dans %uj %uh",  // S_EVO_IN_FMT
    "N\202gligences: %u",  // S_MISTAKES_FMT
    "SON ON",  // S_SND_ON
    "SON OFF",  // S_SND_OFF
    "\220VOLUER",  // S_EVO_TAP
    "%s veut se reposer",  // S_FAREWELL_BTN
    "%s se sent abandonn\202...",  // S_RUNAWAY_BTN
    "\220voluer?",  // S_EVO_Q
    "Garder forme",  // S_EVO_KEEP
    "Partir \205 la ferme?",  // S_FAR_Q
    "A la ferme",  // S_FAR_GO
    "Rester ensemble",  // S_FAR_STAY
    "Choisis ton starter",  // S_CHOOSE_STARTER
    "Pas de sprites",  // S_NO_SPRITES
    "Charge-les sur la SD",  // S_LOAD_SPRITES
    "Malade...",  // S_SICK
    "Garder",  // S_COLLECT
    "Rel\203cher",  // S_RELEASE
    "FERME %u",  // S_FARM_FMT
    "Ferme vide",  // S_FARM_EMPTY
    "\220changer",  // S_SWAP
    "Fais \202clore l'oeuf",  // S_HATCH_FIRST
    "Direction la ferme!",  // S_TO_FARM
    "Il faut une carte SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNYS",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "MAGASIN  %ld",  // S_SHOP_FMT
    "SAC",  // S_BAG
    "BONBON",  // S_ITEM_CANDY
    "M\220DICAMENT",  // S_ITEM_MEDICINE
    "POTION FORCE",  // S_ITEM_POTION_STR
    "POTION VIT.",  // S_ITEM_POTION_SPD
    "CHARME",  // S_ITEM_SHINY_CHARM
    "OEUF",  // S_ITEM_EGG_COMMON
    "OEUF RARE",  // S_ITEM_EGG_RARE
    "OEUF L\220GENDE",  // S_ITEM_EGG_LEGEND
    "Achet\202!",  // S_BOUGHT
    "Pas assez de points",  // S_NO_POINTS
    "Plus rien - magasin",  // S_NONE_LEFT
    "Utilis\202!",  // S_USED
    "D\202j\205 au max",  // S_MAXED
    "Pas malade",  // S_NOT_SICK
    "Sur le prochain oeuf",  // S_CHARM_AUTO
    "Aucun Pok\202mon",  // S_NO_PARTNER
    "Prends un oeuf",  // S_PICK_EGG
    "MAGASIN",  // S_GO_SHOP
    "%u jou\202es %u gagn\202es",  // S_REPORT_FMT
    "+%ld points",  // S_REPORT_PTS_FMT
    "Record battu!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Mobile: rejoins TamaPoke",  // S_WIFI_HINT1
    "ouvre 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi sauv\202",  // S_WIFI_SAVED
    "Synchro \202checs...",  // S_SYNCING
    "Synchro rat\202e",  // S_SYNC_FAIL
    "Bonne ann\202e!",  // S_HOL_NEWYEAR
    "Bon Nouvel An chinois!",  // S_HOL_CNY
    "F\210te des lanternes!",  // S_HOL_LANTERN
    "Bonne Saint-Valentin!",  // S_HOL_VALENTINE
    "Joyeuses P\203ques!",  // S_HOL_EASTER
    "Bonne f\210te des mamans!",  // S_HOL_MOTHER
    "F\210te des bateaux-dragons!",  // S_HOL_DRAGONBOAT
    "Bonne f\210te des papas!",  // S_HOL_FATHER
    "Bonne f\210te du Canada!",  // S_HOL_CANADA
    "F\210te de la mi-automne!",  // S_HOL_MIDAUTUMN
    "Bonne Action de gr\203ce!",  // S_HOL_THANKSGIVING
    "Joyeux Halloween!",  // S_HOL_HALLOWEEN
    "Joyeux No\211l!",  // S_HOL_CHRISTMAS
    "Bon anniversaire %s!",  // S_HOL_BIRTHDAY
    "DEX %s COMPLET!",  // S_REGION_DONE_FMT
    "+%d pts  Oeuf shiny!",  // S_REGION_REWARD_FMT
    "L\220GENDE SHINY",  // S_ITEM_EGG_REGION
    "Adore la pluie!",  // S_WX_LIKE_RAIN
    "D\202teste la pluie...",  // S_WX_HATE_RAIN
    "Neige! Youpi!",  // S_WX_LIKE_SNOW
    "Brr... trop froid",  // S_WX_COLD
    "Quel beau soleil!",  // S_WX_LIKE_SUN
    "PAS DU JOUR %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Aucun souvenir",  // S_ALBUM_EMPTY
    "Retraite \205 la ferme",  // S_END_FAREWELL
    "S'est enfui",  // S_END_RUNAWAY
    "Rel\203ch\202",  // S_END_RELEASE
    "A la ferme",  // S_END_FARM
    "Tranquille",  // S_NAT_EASY
    "Gourmand",  // S_NAT_GLUTTON
    "Joueur",  // S_NAT_PLAYFUL
    "Propre",  // S_NAT_TIDY
    "Dormeur",  // S_NAT_LAZY
    "Bonjour!",  // S_SAY_MORNING
    "J'ai sommeil...",  // S_SAY_NIGHT
    "Je veux une baie...",  // S_SAY_HUNGRY
    "Un bain?",  // S_SAY_DIRTY
    "Joue avec moi!",  // S_SAY_BORED
    "Si fatigu\202...",  // S_SAY_TIRED
    "Tu as gagn\202 %u fois!",  // S_SAY_CHESS_WIN_FMT
    "Belles parties hier!",  // S_SAY_CHESS_PLAYED
    "Je t'aime, %s!",  // S_SAY_LOVE
    "Salut!",  // S_SAY_HI
    "Mon ventre grogne",  // S_SAY_GLUTTON
    "On joue!",  // S_SAY_PLAYFUL
    "J'aime \210tre propre",  // S_SAY_TIDY
    "Encore cinq minutes",  // S_SAY_LAZY
    "Quel beau jour",  // S_SAY_EASY
    "Noeud",  // S_ACC_BOW
    "Fleur",  // S_ACC_FLOWER
    "Casq.",  // S_ACC_CAP
    "Ch. sorci\212re",  // S_ACC_WITCH
    "Haut-forme",  // S_ACC_TOPHAT
    "Couronne",  // S_ACC_CROWN
    "ACCESSOIRES",  // S_ACCESSORIES
    "ACHET\220",  // S_OWNED
    "PORT\220",  // S_WEARING
    "\220quip\202!",  // S_PUT_ON
    "Enlev\202",  // S_TAKE_OFF
    "%s vient te voir!",  // S_VISIT_FMT
    "Pas de copie",  // S_NO_BACKUP
    "Restaurer cette copie?",  // S_RESTORE_Q
    "Restauration...",  // S_RESTORING
    "C'est doux~",  // S_SAY_STROKE
    "FERME: R\220COLTE!",  // S_HARVEST
    "+%u pts",  // S_HARVEST_PTS_FMT
    "H\202h\202~",  // S_SAY_HEAD
    "Hihi hihi!",  // S_SAY_BELLY
    "Haha, \207a chatouille!",  // S_SAY_TICKLE
    "H\202, arr\210te!",  // S_SAY_ANNOYED
    "Youpiii!",  // S_SAY_SPIN
    "Trop bon!",  // S_SAY_YUM
    "Trop cool!",  // S_SAY_FUN
    "*s'\202tire*",  // S_SAY_STRETCH
    "J'ai pris mon rem\212de!",  // S_SAY_SELFMED
    "POTION OEUF",  // S_ITEM_POTION_HATCH
    "Pas n\202cessaire",  // S_CANT_USE
    "BLOQU\220",  // S_REGION_LOCKED
    "Enregistre chaque Pok\202mon d'oeuf de",  // S_UNLOCK_HINT
    "R\220GION OUVERTE",  // S_REGION_UNLOCK
    "se fatigue %u%% moins",  // S_FX_STA_FMT
    "perd %u%% moins de joie",  // S_FX_VIT_FMT
    "%u%% moins de maladies",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DIM",  // S_WD_0
    "LUN",  // S_WD_1
    "MAR",  // S_WD_2
    "MER",  // S_WD_3
    "JEU",  // S_WD_4
    "VEN",  // S_WD_5
    "SAM",  // S_WD_6
    "STATS",  // S_STATS
    "\220lev\202s",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "R\202gions libres",  // S_ST_UNLOCKED
    "R\202gions finies",  // S_ST_DONE
    "S\202rie record",  // S_ST_STREAK
    "M\202dailles",  // S_ST_MEDALS
    "Pas",  // S_ST_STEPS
    "Points \202checs",  // S_ST_CHESS
    "Ferme",  // S_ST_FARM
    "tape: ouvrir",  // S_TAP_OPEN
    "SYNCHRO",  // S_SYNC_NOW
    "Rien de nouveau",  // S_SYNC_NONE
    "et ton pseudo chess.com",  // S_WIFI_HINT3
    "Pseudo chess.com: va dans WI-FI",  // S_NEED_CHESS
    "10 000 pas! +10 pts",  // S_SAY_STEP_BONUS
    "ACTIVIT\220S",  // S_HUB_TITLE
    "TOURNOI",  // S_HUB_SPORTS
    "Gagne une M\202ga-Gemme",  // S_HUB_SPORTS_HINT
    "Il dort...",  // S_ASLEEP
    "glisse droite: retour",  // S_SWIPE_R_BACK
    "M\220GA-GEMME",  // S_ITEM_MEGA_STONE
    "M\220GA-%s%s",  // S_MEGA_NAME_FMT
    "Pas de M\202ga",  // S_MEGA_NO_FORM
    "D\202j\205 M\202ga",  // S_MEGA_ALREADY
    "M\220GA-\220VOLUTION!",  // S_SAY_MEGA
    "Redevenu normal",  // S_SAY_MEGA_END
    "100m SPRINT",  // S_EV_SPRINT
    "HAIES",  // S_EV_HURDLES
    "50m NAGE",  // S_EV_SWIM
    "SAUT LONG",  // S_EV_LONGJUMP
    "SAUT HAUT",  // S_EV_HIGHJUMP
    "Vitesse d'abord",  // S_HOW_SPRINT
    "Vitesse et saut",  // S_HOW_HURDLES
    "Vitesse et endurance",  // S_HOW_SWIM
    "Force et vitesse",  // S_HOW_LONGJUMP
    "Force d'abord",  // S_HOW_HIGHJUMP
    "touche: jouer",  // S_TAP_START
    "ALLEZ!",  // S_GO
    "OR!",  // S_GOLD
    "ARGENT",  // S_SILVER
    "BRONZE",  // S_BRONZE
    "M\202ga-Gemme gagn\202e!",  // S_GOT_STONE
    "Gemme du jour d\202j\205 gagn\202e",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s et %s",  // S_VS_FMT
    "Trop fatigu\202",  // S_TOO_TIRED
    "TOI",  // S_YOU
    "Bonus: \220lectrik, Combat",  // S_BONUS_SPRINT
    "Bonus: Combat, Insecte",  // S_BONUS_HURDLES
    "Bonus: Eau, Glace",  // S_BONUS_SWIM
    "Bonus: Combat, Vol",  // S_BONUS_LONGJUMP
    "Bonus: Vol, Psy",  // S_BONUS_HIGHJUMP
    "Toi +%u%%",  // S_BONUS_UP_FMT
    "Toi -%u%%",  // S_BONUS_DOWN_FMT
    "Dans l'herbe: ",  // S_GRASS_FOUND
    "Code pas du mobile",  // S_ST_PHONE
    "HALTERES",  // S_EV_LIFT
    "ESCALADE",  // S_EV_CLIMB
    "PLONGEON",  // S_EV_DIVE
    "PATINAGE",  // S_EV_SKATE
    "FLAMBEAU",  // S_EV_TORCH
    "CROSS",  // S_EV_TRAIL
    "Force d'abord",  // S_HOW_LIFT
    "Force et vitesse",  // S_HOW_CLIMB
    "Technique d'abord",  // S_HOW_DIVE
    "Vitesse d'abord",  // S_HOW_SKATE
    "Endurance d'abord",  // S_HOW_TORCH
    "Un peu de tout",  // S_HOW_TRAIL
    "Bonus: Combat, Acier, Roche",  // S_BONUS_LIFT
    "Bonus: Roche, Sol, Insecte",  // S_BONUS_CLIMB
    "Bonus: Eau, Psy, Vol",  // S_BONUS_DIVE
    "Bonus: Glace, F\202e",  // S_BONUS_SKATE
    "Bonus: Feu, Dragon",  // S_BONUS_TORCH
    "Bonus: T\202n\212bres, Spectre, Poison",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pts",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "ARENES",  // S_GYMS
    "ARENES %s",  // S_GYMS_TITLE_FMT
    "Badges %u/8",  // S_BADGES_FMT
    "LIGUE",  // S_LEAGUE
    "MAITRE",  // S_CHAMPION
    "glisse: r\202gions",  // S_GYMS_HINT
    "Gagne d'abord les 8 badges",  // S_LEAGUE_LOCKED
    "D\202j\205 tent\202 aujourd'hui",  // S_GYM_TRIED
    "Gagne le badge d'avant",  // S_GYM_NEED_BADGE
    "Il faut 2 \205 la ferme",  // S_NEED_FARM2
    "Conseil 4",  // S_ELITE
    "Ma\214tre",  // S_CHAMP_ROLE
    "D\220FIER",  // S_CHALLENGE
    "REVANCHE",  // S_REMATCH
    "CHOISIS 2",  // S_PICK_TWO
    "SUIVANT",  // S_NEXT
    "\220QUIPE",  // S_LINEUP
    "Touche pour \202changer",  // S_LINEUP_HINT
    "JOUER",  // S_START
    "%s  Manche %u/3",  // S_ROUND_FMT
    "Gagn\202!",  // S_ROUND_WON
    "Perdu",  // S_ROUND_LOST
    "touche: suite",  // S_TAP_NEXT
    "%s obtenu!",  // S_GOT_BADGE_FMT
    "En plus: %s",  // S_ALSO_GOT_FMT
    "Perdu. R\202essaie demain",  // S_GYM_LOST
    "MAITRE!",  // S_LEAGUE_WON
    "Ligue finie. Reviens demain",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Feu",  // S_TY_FIRE
    "Eau",  // S_TY_WATER
    "Plante",  // S_TY_GRASS
    "\220lectrik",  // S_TY_ELECTRIC
    "Glace",  // S_TY_ICE
    "Combat",  // S_TY_FIGHTING
    "Poison",  // S_TY_POISON
    "Sol",  // S_TY_GROUND
    "Vol",  // S_TY_FLYING
    "Psy",  // S_TY_PSYCHIC
    "Insec.",  // S_TY_BUG
    "Roche",  // S_TY_ROCK
    "Spectre",  // S_TY_GHOST
    "Dragon",  // S_TY_DRAGON
    "T\202n\212b.",  // S_TY_DARK
    "Acier",  // S_TY_STEEL
    "F\202e",  // S_TY_FAIRY
    "%u badges",  // S_BADGES_TOTAL_FMT
    "JEUX",  // S_HUB_FUN
    "P\210che, verger, mine",  // S_HUB_FUN_HINT
    "JEUX  %ld",  // S_FUN_TITLE_FMT
    "VERGER",  // S_FUN_GARDEN
    "PECHE",  // S_FUN_FISH
    "MINE",  // S_FUN_MINE
    "TR\220SOR",  // S_FUN_QUEST
    "Plante Insecte Sol Poison F\202e",  // S_NEED_GARDEN
    "Il faut Eau Glace Dragon",  // S_NEED_FISH
    "Il faut Roche Acier Combat Feu",  // S_NEED_MINE
    "Normal Vol \220lec Psy Spectre T\202n\212bres",  // S_NEED_QUEST
    "%u dispo",  // S_FUN_WHO_FMT
    "%u pts",  // S_PTS_COST_FMT
    "\220checs: double chance!",  // S_LUCK_WON
    "Jou\202 aux \202checs: +1 butin",  // S_LUCK_PLAYED
    "Les \202checs portent chance",  // S_LUCK_NONE
    "QUI Y VA?",  // S_WHO_GOES
    "En qu\210te de tr\202sors",  // S_AWAY
    "Encore %u min",  // S_MIN_LEFT_FMT
    "Encore %u h",  // S_HOURS_LEFT_FMT
    "M\226rs: %u",  // S_RIPE_FMT
    "Revenu! R\202cup\212re",  // S_QUEST_BACK
    "PLANTER",  // S_PLANT
    "ARROSER",  // S_WATER
    "R\220COLTE",  // S_REAP
    "Arros\202",  // S_WATERED
    "M\226r!",  // S_RIPE
    "Heure non r\202gl\202e",  // S_TIME_UNSET
    "LANCER",  // S_CAST
    "Attends que \207a morde",  // S_WAIT_BITE
    "Vite! Tape!",  // S_BITE
    "Belle prise!",  // S_GREAT_CATCH
    "Juste un petit",  // S_SMALL_CATCH
    "CREUSE",  // S_DIG
    "Tape le rocher!",  // S_TAP_ROCK
    "PARTIR",  // S_GO_OUT
    "Revient dans 1 h",  // S_BACK_IN_HOUR
    "R\220CUP\220RER",  // S_CLAIM
    "Quelqu'un est d\202j\205 parti",  // S_QUEST_BUSY
    "Tu obtiens",  // S_LOOT
    "FRUIT FORCE",  // S_ITEM_FRUIT_STA
    "FRUIT END.",  // S_ITEM_FRUIT_RES
    "FRUIT VIT.",  // S_ITEM_FRUIT_VIT
    "FRUIT D'OR",  // S_ITEM_FRUIT_GOLD
    "POISSON",  // S_ITEM_FISH
    "PERLE",  // S_ITEM_PEARL
    "\220CLAT M\220GA",  // S_ITEM_SHARD
    "OEUF EAU",  // S_ITEM_EGG_WATER
    "OEUF FOSSILE",  // S_ITEM_EGG_FOSSIL
    "Assez pour aujourd'hui: go\226ter",  // S_FRUIT_FULL
    "10 \202clats = 1 M\202ga-Gemme",  // S_SHARD_AUTO
    "FOR +3",  // S_FRUIT_STA_UP
    "END +3",  // S_FRUIT_RES_UP
    "VIT +3",  // S_FRUIT_VIT_UP
    "Tout +3, trop bien!",  // S_FRUIT_GOLD_UP
    "Si content!",  // S_PEARL_HAPPY
    "Miam, rassasi\202!",  // S_FISH_YUM
    "FERME",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RESTAURER",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Fort en: %s, %s",  // S_GOOD_AT_FMT
    "PV %u  ATT %u  D\220F %u  VIT %u",  // S_BASE_FMT
    "FOR %u  END %u  VIT %u",  // S_TRAIN_FMT
    "Change de co\202quipiers,",  // S_GYM_TIP1
    "ou donne-leur des fruits",  // S_GYM_TIP2
    "Badges",  // S_ST_BADGES
    "Titres Ligue",  // S_ST_CHAMP
    "Trouvailles",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Acheter: %u pts?",  // S_BUY_FOR_FMT
    "D\202penser %u pts?",  // S_SPEND_Q_FMT
    "POINTS  %ld",  // S_BOOK_FMT
    "La semaine",  // S_THIS_WEEK
    "\220checs +%u, %u gagn\202es",  // S_BOOK_CHESS_FMT
    "Pas +%u  Autre +%u",  // S_BOOK_IN_FMT
    "Magasin -%u  Jeux -%u",  // S_BOOK_OUT_FMT
    "Sem. pass\202e: +%u  -%u",  // S_BOOK_LAST_FMT
    "Surtout gagn\202s aux \202checs!",  // S_BOOK_CHESS_TOP
    "Joue aux \202checs, gagne plus",  // S_BOOK_MORE_CHESS
    "SEM. PASS\220E",  // S_WEEK_BANNER
    "\220checs +%u, d\202pens\202 %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "%u min auj., +%u pts",  // S_HOCKEY_FMT
    "%u min aujourd'hui (max atteint)",  // S_HOCKEY_MAX_FMT
    "AMIS",  // S_HUB_LINK
    "Approche les TamaPoke",  // S_HUB_LINK_HINT
    "Recherche d'amis...",  // S_LINK_WAITING
    "Encore personne",  // S_LINK_NOBODY
    "Touche: \210tre amis",  // S_LINK_TAP
    "Ami, connect\202",  // S_LINK_FRIEND_OK
    "Ami",  // S_LINK_FRIEND
    "Reconnecter",  // S_LINK_REPAIR
    "Trop loin",  // S_LINK_FAR
    "A mettre \205 jour",  // S_LINK_UPDATE
    "Dresseur de %s",  // S_LINK_ASK_FMT
    "Devenir amis?",  // S_LINK_ASK2
    "veut \210tre ton ami",  // S_LINK_ASKED2
    "Attente du OUI...",  // S_LINK_WAIT_YES
    "Pareil sur les deux?",  // S_LINK_CODE_HINT
    "Tu es ami avec %s!",  // S_LINK_DONE_FMT
    "\200a n'a pas march\202, r\202essaie",  // S_LINK_FAIL
    "R\202ponse: non",  // S_LINK_SAID_NO
    "Reconnecter?",  // S_LINK_REPAIR_Q
    "Liste d'amis pleine",  // S_LINK_FULL
    "JOUER",  // S_FR_PLAY
    "Sauter ensemble",  // S_FR_PLAY_SUB
    "CADEAU",  // S_FR_GIFT
    "De ton sac",  // S_FR_GIFT_SUB
    "COURSE",  // S_FR_RACE
    "\220preuves du tournoi",  // S_FR_RACE_SUB
    "ARENE",  // S_FR_GYM
    "Toi 2 + ami 1",  // S_FR_GYM_SUB
    "PHOTOS",  // S_FR_PHOTO
    "D\202j\205 %u",  // S_FR_PHOTO_SUB_FMT
    "Ami \205 mettre \205 jour",  // S_FR_OLD
    "Les 2: touchez vos Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Tope l\205!",  // S_FR_HIFIVE
    "Quel cadeau?",  // S_FR_GIFT_PICK
    "Ton sac est vide",  // S_FR_GIFT_EMPTY
    "L'offrir?",  // S_FR_GIFT_Q
    "Attente de r\202ponse...",  // S_FR_GIFT_WAIT
    "%s t'envoie",  // S_FR_GIFT_IN_FMT
    "%s. L'accepter?",  // S_FR_GIFT_IN2_FMT
    "Cadeau livr\202!",  // S_FR_GIFT_SENT
    "Pas pris: remis dans ton sac",  // S_FR_GIFT_BACK
    "Re\207u: %s!",  // S_FR_GIFT_GOT_FMT
    "%s veut une course",  // S_FR_RACE_IN_FMT
    "%s veut une ar\212ne",  // S_FR_GYM_IN_FMT
    "%s - jouer?",  // S_FR_GO_Q_FMT
    "On attend ton ami...",  // S_FR_WAIT_FRIEND
    "Ton ami est occup\202",  // S_FR_BUSY
    "Son Pok\202mon ne peut pas venir",  // S_FR_CANT
    "Ton ami est parti",  // S_FR_GONE
    "Choisis 1 de la ferme",  // S_PICK_ONE
    "Gagn\202 ensemble!",  // S_FR_WON
    "Perdu cette fois",  // S_FR_LOST
    "Aucune photo",  // S_FR_NO_PHOTOS
    "Courez!",  // S_FR_RUN
    "Attrapez!",  // S_FR_CATCH
    "Dansez!",  // S_FR_DANCE
    "SE VOIR",  // S_LINK_TITLE
    "Se voir, \202crire",  // S_HUB_FRIENDS_SUB
    "Visite, carte, cadeau",  // S_ML_READY
    "Voyez-vous d'abord",  // S_ML_NEED_MEET
    "Pas encore d'amis",  // S_ML_NO_FRIENDS
    "SYNCHRO",  // S_ML_SYNC
    "Synchro bient\223t",  // S_ML_SYNCING
    "VISITE",  // S_ML_VISIT
    "Envoie ton partenaire",  // S_ML_VISIT_SUB
    "CARTE",  // S_ML_CARD
    "Un messager l'apporte",  // S_ML_CARD_SUB
    "CADEAU",  // S_ML_GIFT
    "%u en route",  // S_ML_ONWAY_FMT
    "Choisis un messager",  // S_ML_PICK_MSGR
    "Quel message?",  // S_ML_PICK_PHRASE
    "Choisis une image",  // S_ML_PICK_STICKER
    "%s l'apportera",  // S_ML_CARRIES_FMT
    "L'envoyer?",  // S_ML_SEND_Q
    "Voir %s?",  // S_ML_VISIT_Q_FMT
    "Envoy\202! Arrive \205 la prochaine synchro",  // S_ML_SENT
    "Trop de lettres, attends un peu",  // S_ML_FULL
    "Visites du jour finies",  // S_ML_LIMIT
    "De %s:",  // S_ML_FROM_CARD_FMT
    "%s t'envoie:",  // S_ML_FROM_GIFT_FMT
    "%s t'envoie %s en visite!",  // S_ML_VISITED_FMT
    "Un cadeau est revenu dans ton sac",  // S_ML_BACK
    "Touche: ouvrir",  // S_ML_TAP
    "Coucou!",  // S_PH_HELLO
    "Pense \205 toi!",  // S_PH_MISS
    "On joue!",  // S_PH_PLAY
    "A demain!",  // S_PH_TOMORROW
    "Bonjour!",  // S_PH_MORNING
    "Beaux r\210ves!",  // S_PH_DREAMS
    "Merci!",  // S_PH_THANKS
    "Tu vas y arriver!",  // S_PH_CHEER
    "Bon anniversaire!",  // S_PH_BIRTHDAY
    "Super journ\202e!",  // S_PH_HAPPY
    "J'ai gagn\202 aux \202checs!",  // S_PH_CHESS
    "Mon Pok\202mon a \202volu\202!",  // S_PH_EVOLVED
    "COPIE",  // S_BACKUP
    "SAUVER",  // S_BK_SAVE
    "Faire une copie?",  // S_BK_SAVE_Q
    "Copie sauv\202e",  // S_BK_SAVED
    "Copie rat\202e",  // S_BK_FAIL
    "BONUS",  // S_REWARD_BANNER
    "+%u pts (%u auj.)",  // S_REWARD_FMT
    "Hockey +%u  Bonus +%u",  // S_BOOK_EXTRA_FMT
    "Il dort: pas d'\202volution",  // S_EVO_ASLEEP
    "Sa forme suivante est \205 la ferme",  // S_EVO_FARM
    "Ville r\202gl\202e",  // S_PLACE_OK
    "Ville introuvable",  // S_PLACE_BAD
    "POTION END.",  // S_ITEM_POTION_END
    "FORT",  // S_VOL_HIGH
    "MOYEN",  // S_VOL_MED
    "DOUX",  // S_VOL_LOW
    "%uh %umin pour Niv.%u",  // S_NEXT_LVL_H_FMT
    "R\212gle d'abord le WI-FI",  // S_ML_NO_WIFI
    "Enregistre 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
    "MENTHE",  // S_ITEM_MINT
    "Il y en a d\202j\205 un \205 la ferme",  // S_FARM_HAS_ONE
    "\220CHANGER",  // S_FR_TRADE
    "Pok\202mon de la ferme",  // S_FR_TRADE_SUB
    "%s veut \202changer :",  // S_FR_TRADE_IN_FMT
    "\220changer!",  // S_FR_TRADE_GO
    "Tu as re\207u %s!",  // S_FR_TRADE_GOT_FMT
    "Pas d'\202change cette fois",  // S_FR_TRADE_NO
    "%s en a d\202j\205 un",  // S_FR_TRADE_HAS_FMT
    "Choisis-en un autre",  // S_FR_TRADE_SAME
    "BONBON CHROMA",  // S_ITEM_SHINY_CANDY
    "%s est chromatique!",  // S_SHINY_NOW_FMT
    "Pas de couleurs chroma",  // S_NO_SHINY_ART
    "Inviter",  // S_G_INVITE
    "Invitation possible",  // S_G_READY
    "%s: avant %u h",  // S_G_WAIT_FMT
    "On attend %s",  // S_G_LATE_FMT
    "%s en visite",  // S_G_STAYING_FMT
    "%s: plus tard",  // S_G_DECLINED_FMT
    "Dans %u h",  // S_G_AGAIN_FMT
    "%s en chemin",  // S_G_TRAVEL_FMT
    "%s: encore %u h",  // S_G_AT_FMT
    "%s est chez %s",  // S_G_AWAY_FMT
    "Toute la journ\202e",  // S_G_STAY
    "Soir\202e pyjama",  // S_G_NIGHT
    "Au chantier",  // S_G_WORK
    "Retour \205 %u h",  // S_G_TODAY_FMT
    "Retour demain \205 %u h",  // S_G_TOMORROW_FMT
    "Retour apr\212s-demain \205 %u h",  // S_G_LATER_FMT
    "D\212s %u h",  // S_G_FROM_FMT
    "Inviter %s ?",  // S_G_ASK_FMT
    "%s invite ton Pok\202mon !",  // S_G_INVITED_FMT
    "Choisir",  // S_G_PICK
    "Plus tard",  // S_G_NEXT_TIME
    "%s chez %s ?",  // S_G_GO_FMT
    "Choisis ton partenaire",  // S_G_NEW_COMP
    "Il faut un ami \205 la ferme",  // S_G_NEED_COMP
    "De chez %s, voici %s !",  // S_GS_WELCOME
    "Au revoir !",  // S_GS_BYE
    "J'attends un ami pour jouer",  // S_GS_WAIT
    "Me revoil\205 !",  // S_GS_BACK
    "On a marqu\202 %u buts !",  // S_GS_GOALS
    "Petits lits et veilleuse !",  // S_GS_BEDS
    "On a pos\202 %u briques !",  // S_GS_BRICKS
    "Cadeau d'\202quipe: %s",  // S_COOP_GIFT_FMT
    "Plus de cadeau aujourd'hui",  // S_COOP_GIFT_DONE
    "Tu as d\202j\205 gagn\202 ici",  // S_COOP_HAD
    "VUE",  // S_VIEW_SCENE
    "JARDIN",  // S_VIEW_YARD
    "Se d\202couvrent",  // S_REL_STRANGER
    "Se connaissent",  // S_REL_KNOWN
    "Bons amis",  // S_REL_FRIEND
    "Ins\202parables",  // S_REL_CLOSE
    "POSER ICI",  // S_NEST_PUT
    "Jours restants: %u",  // S_NEST_DAYS_FMT
    "Pr\210t! Touche l'oeuf",  // S_NEST_READY
    "D\202j\205 3 oeufs pos\202s",  // S_NEST_FULL
    "Ouvre d'abord une r\202gion",  // S_NEST_LOCKED
    "Tu as trouv\202 un oeuf!",  // S_NEST_FOUND
    "Un jour d'attente en moins",  // S_NEST_POTION
    "Une par jour et par oeuf",  // S_NEST_TODAY
    "Touche-moi",  // S_NEST_TAP
    "Aucun oeuf dehors",  // S_NEST_NONE
    "Quel oeuf?",  // S_NEST_WHICH
    "On le r\202veille?",  // S_NEST_WAKE
    "Le dernier reste",  // S_NEST_LAST
    "Ouvrir cet oeuf?",  // S_NEST_OPEN
    "Plus rien",  // S_NEST_NONEW
    "3 oeufs pour toi!",  // S_NEST_GIFT
    "Dans ton sac",  // S_NEST_BAG
    "Oeufs en attente",  // S_NEST_ROW
    "NOUVEAU!",  // S_HATCH_NEW
    "Commun",  // S_RAR_COMMON
    "Rare",  // S_RAR_RARE
    "L\202gendaire",  // S_RAR_LEGEND
    "Le b\202b\202 va \205 la ferme",  // S_HATCH_FARM
    "Il y a d\202j\205 %s l\205-bas",  // S_HATCH_WHY_FMT
    "Rentrer \205 la maison?",  // S_TRIP_HOME_Q
    "C'est un jour de route",  // S_TRIP_DAY
    "Arriv\202e demain \205 7 h",  // S_TRIP_TMRW
    "Arriv\202e ce matin \205 7 h",  // S_TRIP_TODAY
    "RENTRER",  // S_TRIP_HOME
    "RESTER",  // S_TRIP_STAY
    "En route vers la maison",  // S_TRIP_GOING
    "VOYAGER",  // S_TRIP_KEEP
    "On part en voyage?",  // S_TRIP_GO_Q
    "Un nouveau lieu par jour",  // S_TRIP_GO_HINT
    "Il manque les cartes",  // S_TRIP_NO_MAPS
    "Cartes \205 mettre \205 jour",  // S_TRIP_OLD_MAPS
    "On y est!",  // S_TRIP_HERE
    "De retour \205 la maison!",  // S_TRIP_BACK
    "Ciel clair",  // S_SKY_CLEAR
    "Nuageux",  // S_SKY_CLOUDY
    "Brouillard",  // S_SKY_FOG
    "Pluie",  // S_SKY_RAIN
    "Neige",  // S_SKY_SNOW
    "Orage",  // S_SKY_STORM
    "Jour",  // S_SKY_DAY
    "Soir",  // S_SKY_DUSK
    "Nuit",  // S_SKY_NIGHT
    "Aube",  // S_SKY_DAWN
    "Nouveau tampon!",  // S_STAMP_NEW
    "Tampon d\202j\205 obtenu",  // S_STAMP_HAD
    "ATLAS",  // S_HUB_MAPBOOK
    "Tampons %u",  // S_STAMPS_TOTAL_FMT
    "Tampons %u/%u",  // S_MAP_STAMPS_FMT
    "Pas encore ouvert",  // S_MAP_LOCKED
    "Aucune carte",  // S_MAP_NO_CARDS
    "tape: cartes",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "VUE quand l'oeuf \202clot",  // S_VIEW_EGGS
    "VUE au retour \205 la maison",  // S_VIEW_TRIP
    "V\202rifie la carte SD",  // S_TRIP_CHECK_SD
    "Mets la SD et red\202marre",  // S_TRIP_RESTART
    "Cartes de voyage %d/%d",  // S_TRIP_PACKS
    "manque %s",  // S_TRIP_MISSING
    "%s \205 changer",  // S_TRIP_UPDATE
    "Plus rien",  // S_NONE
    "Assez pour aujourd'hui",  // S_FRUIT_FULL_FARM
    "VOIX",  // S_VZ_TITLE
    "Appuie et parle",  // S_VZ_HOLD
    "L\203che pour finir",  // S_VZ_REC
    "Appuie plus longtemps",  // S_VZ_SHORT
    "Touche pour \202couter",  // S_VZ_TAP
    "Refaire",  // S_VZ_AGAIN
    "Envoyer",  // S_VZ_SEND
    "Dernier message",  // S_VZ_LAST
    "Active le son",  // S_VZ_MUTE
    "Micro en panne",  // S_VZ_NOMIC
    "Voix de %s",  // S_VZ_FROM_FMT
    "Moi: %s",  // S_ME_FMT
    "MON NOM:",  // S_MY_NAME
    "SURNOM:",  // S_NICK
    "OK, tes amis le verront",  // S_NAME_SAVED
    "Pas enregistr\202",  // S_NAME_FAIL
    "Temps de jeu",  // S_PT_TITLE
    "Choisis un code",  // S_PT_CHOOSE
    "Tape-le encore",  // S_PT_AGAIN
    "Code parent",  // S_PT_CODE
    "Codes diff\202rents",  // S_PT_MISMATCH
    "Mauvais code",  // S_PT_WRONG
    "Attends une minute",  // S_PT_WAIT
    "Choisis un autre code",  // S_PT_OTHER
    "Jouer",  // S_PT_PLAY
    "Repos",  // S_PT_REST
    "Repos imm\202diat",  // S_PT_NOW
    "LANCER",  // S_PT_START
    "STOP",  // S_PT_STOP
    "Changer le code",  // S_PT_CHG
    "Minuteur lanc\202",  // S_PT_STARTED
    "Minuteur arr\210t\202",  // S_PT_STOPPED
    "Code enregistr\202",  // S_PT_CODE_OK
    "Encore 5 minutes",  // S_PT_WARN5
    "Encore 1 minute",  // S_PT_WARN1
    "Temps de repos",  // S_PT_REST_TITLE
    "Retour dans %u min",  // S_PT_BACK_M_FMT
    "Retour dans %uh %um",  // S_PT_BACK_HM_FMT
    "Retour dans %u h",  // S_PT_BACK_H_FMT
    "On peut jouer!",  // S_PT_DONE
    "%uh %um",  // S_PT_HM_FMT
  },
  // ---------------- DE ----------------
  {
    "Entwickelt sich!",  // S_EVOLVING
    "Mampf mampf!",  // S_EATING
    "Gef\204llt ihm!",  // S_LIKES
    "Hat Hunger!",  // S_HUNGRY
    "Braucht ein Bad!",  // S_NEEDS_BATH
    "Ersch\224pft...",  // S_EXHAUSTED
    "Traurig...",  // S_SAD
    "Etwas rundlich...",  // S_CHUBBY
    "Es ist SHINY!!",  // S_IS_SHINY
    "Es ist froh",  // S_HAPPY
    "DANKE! Bis bald auf der Farm",  // S_FAREWELL
    "Es ist weg...",  // S_RUNAWAY
    "Tsch\201ss! Winkt",  // S_GOODBYE
    "EI",  // S_EGG_HDR
    "Legend\204res Ei!?",  // S_EGG_LEGEND
    "Seltenes Ei!",  // S_EGG_RARE
    "Ber\201hre das Ei...",  // S_EGG_TOUCH
    "Es bewegt sich!",  // S_EGG_MOVES
    "Fast so weit!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s freilassen?",  // S_RELEASE_FMT
    "JA",  // S_YES
    "NEIN",  // S_NO
    "OPTIONEN",  // S_SET_TIME
    "nach oben: zur\201ck",  // S_CLOCK_CANCEL
    "Sprache",  // S_LANG_LABEL
    "MEDAILLE!",  // S_MEDAL_BANNER
    "TOLL!",  // S_GREAT
    "%u TAGE SERIE!",  // S_STREAK_DAYS_FMT
    "SERIE %u  rek %u",  // S_STREAK_FMT
    "BND",  // S_VIN
    "ALTER %lu Tage",  // S_INFO_FMT
    "Name tippen: umbenennen",  // S_RENAME_HINT
    "WERTE",  // S_BATTLE
    "KRA",  // S_STAT_ATK
    "AUS",  // S_STAT_DEF
    "INI",  // S_STAT_SPE
    "GEW",  // S_STAT_WGT
    "MEDAILLEN %d/%d",  // S_MEDALS_FMT
    "tippen: zur\201ck",  // S_BACK
    "NAME:",  // S_NAME
    "tipp: zur\201ck",  // S_DETAIL_BACK
    "ESS",  // S_BAR_FOOD
    "FRO",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "HYG",  // S_BAR_HYG
    "FORTSCHRITT",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u min bis Lv.%u",  // S_NEXT_LVL_FMT
    "ENTWICKLUNG",  // S_EVO_LABEL
    "Endform",  // S_FINAL_FORM
    "Bereit zur Entwicklung!",  // S_EVO_READY
    "Alles >=40 zur Entwicklung",  // S_EVO_BLOCKED
    "Entwicklung in %uT %uh",  // S_EVO_IN_FMT
    "Patzer: %u",  // S_MISTAKES_FMT
    "TON AN",  // S_SND_ON
    "TON AUS",  // S_SND_OFF
    "ENTWICKELN",  // S_EVO_TAP
    "%s will zur Farm",  // S_FAREWELL_BTN
    "%s f\201hlt sich verlassen...",  // S_RUNAWAY_BTN
    "Entwickeln?",  // S_EVO_Q
    "Form behalten",  // S_EVO_KEEP
    "Zur Farm schicken?",  // S_FAR_Q
    "Zur Farm",  // S_FAR_GO
    "Zusammen bleiben",  // S_FAR_STAY
    "W\204hle deinen Starter",  // S_CHOOSE_STARTER
    "Keine Sprites",  // S_NO_SPRITES
    "Auf die SD laden",  // S_LOAD_SPRITES
    "Ist krank...",  // S_SICK
    "Behalten",  // S_COLLECT
    "Freilassen",  // S_RELEASE
    "FARM %u",  // S_FARM_FMT
    "Farm ist leer",  // S_FARM_EMPTY
    "Tauschen",  // S_SWAP
    "Erst das Ei ausbr\201ten",  // S_HATCH_FIRST
    "Ab auf die Farm!",  // S_TO_FARM
    "Braucht SD-Karte",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "EINALL",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "SHOP  %ld",  // S_SHOP_FMT
    "BEUTEL",  // S_BAG
    "BONBON",  // S_ITEM_CANDY
    "MEDIZIN",  // S_ITEM_MEDICINE
    "KRAFTTRANK",  // S_ITEM_POTION_STR
    "TEMPOTRANK",  // S_ITEM_POTION_SPD
    "SHINYPIN",  // S_ITEM_SHINY_CHARM
    "EI",  // S_ITEM_EGG_COMMON
    "SELTENES EI",  // S_ITEM_EGG_RARE
    "LEGENDEN-EI",  // S_ITEM_EGG_LEGEND
    "Gekauft!",  // S_BOUGHT
    "Nicht genug Punkte",  // S_NO_POINTS
    "Keins mehr - Shop",  // S_NONE_LEFT
    "Fertig!",  // S_USED
    "Schon am Maximum",  // S_MAXED
    "Nicht krank",  // S_NOT_SICK
    "Gilt f\201rs n\204chste Ei",  // S_CHARM_AUTO
    "Kein Partner",  // S_NO_PARTNER
    "W\204hle ein Ei",  // S_PICK_EGG
    "SHOP",  // S_GO_SHOP
    "%u Spiele %u Siege",  // S_REPORT_FMT
    "+%ld Punkte",  // S_REPORT_PTS_FMT
    "Neuer Rekord!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Handy: TamaPoke verbinden",  // S_WIFI_HINT1
    "\224ffne 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi gemerkt",  // S_WIFI_SAVED
    "Lade Schachspiele...",  // S_SYNCING
    "Sync-Fehler",  // S_SYNC_FAIL
    "Frohes neues Jahr!",  // S_HOL_NEWYEAR
    "Frohes Mondneujahr!",  // S_HOL_CNY
    "Laternenfest!",  // S_HOL_LANTERN
    "Sch\224nen Valentinstag!",  // S_HOL_VALENTINE
    "Frohe Ostern!",  // S_HOL_EASTER
    "Sch\224nen Muttertag!",  // S_HOL_MOTHER
    "Drachenbootfest!",  // S_HOL_DRAGONBOAT
    "Sch\224nen Vatertag!",  // S_HOL_FATHER
    "Sch\224nen Kanadatag!",  // S_HOL_CANADA
    "Frohes Mondfest!",  // S_HOL_MIDAUTUMN
    "Frohes Erntedankfest!",  // S_HOL_THANKSGIVING
    "Sch\224nes Halloween!",  // S_HOL_HALLOWEEN
    "Frohe Weihnachten!",  // S_HOL_CHRISTMAS
    "Frohen Geburtstag, %s!",  // S_HOL_BIRTHDAY
    "%s-DEX VOLL!",  // S_REGION_DONE_FMT
    "+%d Pkt.  Shiny-Ei!",  // S_REGION_REWARD_FMT
    "SHINY-LEGENDE",  // S_ITEM_EGG_REGION
    "Liebt den Regen!",  // S_WX_LIKE_RAIN
    "Mag keinen Regen...",  // S_WX_HATE_RAIN
    "Schnee! Juhu!",  // S_WX_LIKE_SNOW
    "Brr... so kalt",  // S_WX_COLD
    "Herrliche Sonne!",  // S_WX_LIKE_SUN
    "SCHRITTE HEUTE %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Keine Erinnerungen",  // S_ALBUM_EMPTY
    "In Rente auf der Farm",  // S_END_FAREWELL
    "Weggelaufen",  // S_END_RUNAWAY
    "In Freiheit",  // S_END_RELEASE
    "Zur Farm",  // S_END_FARM
    "Gelassen",  // S_NAT_EASY
    "Vielfra\341",  // S_NAT_GLUTTON
    "Verspielt",  // S_NAT_PLAYFUL
    "Sauber",  // S_NAT_TIDY
    "Faul",  // S_NAT_LAZY
    "Guten Morgen!",  // S_SAY_MORNING
    "Ich werde m\201de...",  // S_SAY_NIGHT
    "Eine Beere, bitte...",  // S_SAY_HUNGRY
    "Badezeit?",  // S_SAY_DIRTY
    "Spiel mit mir!",  // S_SAY_BORED
    "So m\201de...",  // S_SAY_TIRED
    "%u Spiele gewonnen!",  // S_SAY_CHESS_WIN_FMT
    "Gestern toll gespielt!",  // S_SAY_CHESS_PLAYED
    "Hab dich lieb, %s!",  // S_SAY_LOVE
    "Hallo!",  // S_SAY_HI
    "Mein Bauch knurrt",  // S_SAY_GLUTTON
    "Spielen wir!",  // S_SAY_PLAYFUL
    "Ich bin gern sauber",  // S_SAY_TIDY
    "Noch f\201nf Minuten",  // S_SAY_LAZY
    "So ein sch\224ner Tag",  // S_SAY_EASY
    "Band",  // S_ACC_BOW
    "Blume",  // S_ACC_FLOWER
    "Kappe",  // S_ACC_CAP
    "Hexenhut",  // S_ACC_WITCH
    "Zylinder",  // S_ACC_TOPHAT
    "Krone",  // S_ACC_CROWN
    "ACCESSOIRES",  // S_ACCESSORIES
    "GEKAUFT",  // S_OWNED
    "ANGEZOGEN",  // S_WEARING
    "Angezogen!",  // S_PUT_ON
    "Ausgezogen",  // S_TAKE_OFF
    "%s ist zu Besuch!",  // S_VISIT_FMT
    "Noch kein Backup",  // S_NO_BACKUP
    "Dieses Backup laden?",  // S_RESTORE_Q
    "Lade Backup...",  // S_RESTORING
    "So sch\224n~",  // S_SAY_STROKE
    "FARM-ERNTE!",  // S_HARVEST
    "+%u Pkt.",  // S_HARVEST_PTS_FMT
    "Hihi~",  // S_SAY_HEAD
    "Kicher kicher!",  // S_SAY_BELLY
    "Haha, das kitzelt!",  // S_SAY_TICKLE
    "He, lass das!",  // S_SAY_ANNOYED
    "Huiii!",  // S_SAY_SPIN
    "Lecker!",  // S_SAY_YUM
    "So toll!",  // S_SAY_FUN
    "*streeeck*",  // S_SAY_STRETCH
    "Medizin genommen!",  // S_SAY_SELFMED
    "BRUT-TRANK",  // S_ITEM_POTION_HATCH
    "Jetzt nicht n\224tig",  // S_CANT_USE
    "GESPERRT",  // S_REGION_LOCKED
    "Registriere alle Ei-Pok\202mon aus",  // S_UNLOCK_HINT
    "NEUE REGION!",  // S_REGION_UNLOCK
    "%u%% weniger m\201de",  // S_FX_STA_FMT
    "%u%% weniger traurig",  // S_FX_VIT_FMT
    "%u%% seltener krank",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "SO",  // S_WD_0
    "MO",  // S_WD_1
    "DI",  // S_WD_2
    "MI",  // S_WD_3
    "DO",  // S_WD_4
    "FR",  // S_WD_5
    "SA",  // S_WD_6
    "STATS",  // S_STATS
    "Gepflegt",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regionen offen",  // S_ST_UNLOCKED
    "Regionen fertig",  // S_ST_DONE
    "Beste Serie",  // S_ST_STREAK
    "Medaillen",  // S_ST_MEDALS
    "Schritte",  // S_ST_STEPS
    "Schachpunkte",  // S_ST_CHESS
    "Farm",  // S_ST_FARM
    "tipp: \224ffnen",  // S_TAP_OPEN
    "SYNC",  // S_SYNC_NOW
    "Nichts Neues",  // S_SYNC_NONE
    "auch deinen chess.com-Namen",  // S_WIFI_HINT3
    "chess.com-Name in WI-FI eintragen",  // S_NEED_CHESS
    "10.000 Schritte! +10 Pkt.",  // S_SAY_STEP_BONUS
    "ABENTEUER",  // S_HUB_TITLE
    "TURNIER",  // S_HUB_SPORTS
    "Mega-Stein gewinnen",  // S_HUB_SPORTS_HINT
    "Schl\204ft...",  // S_ASLEEP
    "wisch rechts: zur\201ck",  // S_SWIPE_R_BACK
    "MEGA-STEIN",  // S_ITEM_MEGA_STONE
    "MEGA-%s%s",  // S_MEGA_NAME_FMT
    "Keine Mega-Form",  // S_MEGA_NO_FORM
    "Schon Mega",  // S_MEGA_ALREADY
    "MEGA-ENTWICKELT!",  // S_SAY_MEGA
    "Wieder normal",  // S_SAY_MEGA_END
    "100m-LAUF",  // S_EV_SPRINT
    "H\232RDEN",  // S_EV_HURDLES
    "50m KRAUL",  // S_EV_SWIM
    "WEITSPRUNG",  // S_EV_LONGJUMP
    "HOCHSPRUNG",  // S_EV_HIGHJUMP
    "Tempo z\204hlt",  // S_HOW_SPRINT
    "Tempo & Sprungkraft",  // S_HOW_HURDLES
    "Tempo und Ausdauer",  // S_HOW_SWIM
    "Kraft und Tempo",  // S_HOW_LONGJUMP
    "Kraft z\204hlt",  // S_HOW_HIGHJUMP
    "tippen: Start",  // S_TAP_START
    "LOS!",  // S_GO
    "GOLD!",  // S_GOLD
    "SILBER",  // S_SILVER
    "BRONZE",  // S_BRONZE
    "Mega-Stein erhalten!",  // S_GOT_STONE
    "Stein heute schon geholt",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "gegen %s & %s",  // S_VS_FMT
    "Zu m\201de",  // S_TOO_TIRED
    "DU",  // S_YOU
    "Bonus: Elektro, Kampf",  // S_BONUS_SPRINT
    "Bonus: Kampf, K\204fer",  // S_BONUS_HURDLES
    "Bonus: Wasser, Eis",  // S_BONUS_SWIM
    "Bonus: Kampf, Flug",  // S_BONUS_LONGJUMP
    "Bonus: Flug, Psycho",  // S_BONUS_HIGHJUMP
    "Du +%u%%",  // S_BONUS_UP_FMT
    "Du -%u%%",  // S_BONUS_DOWN_FMT
    "Im Gras: ",  // S_GRASS_FOUND
    "Handy-Schrittcode",  // S_ST_PHONE
    "GEWICHTE",  // S_EV_LIFT
    "KLETTERN",  // S_EV_CLIMB
    "TAUCHEN",  // S_EV_DIVE
    "EISLAUF",  // S_EV_SKATE
    "FACKELLAUF",  // S_EV_TORCH
    "CROSSLAUF",  // S_EV_TRAIL
    "Kraft z\204hlt",  // S_HOW_LIFT
    "Kraft und Tempo",  // S_HOW_CLIMB
    "Technik z\204hlt",  // S_HOW_DIVE
    "Tempo z\204hlt",  // S_HOW_SKATE
    "Ausdauer z\204hlt",  // S_HOW_TORCH
    "Von allem etwas",  // S_HOW_TRAIL
    "Bonus: Kampf, Stahl, Gestein",  // S_BONUS_LIFT
    "Bonus: Gestein, Boden, K\204fer",  // S_BONUS_CLIMB
    "Bonus: Wasser, Psycho, Flug",  // S_BONUS_DIVE
    "Bonus: Eis, Fee",  // S_BONUS_SKATE
    "Bonus: Feuer, Drache",  // S_BONUS_TORCH
    "Bonus: Unlicht, Geist, Gift",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u Pkt.",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "ARENEN",  // S_GYMS
    "%s-ARENEN",  // S_GYMS_TITLE_FMT
    "Orden %u/8",  // S_BADGES_FMT
    "LIGA",  // S_LEAGUE
    "CHAMP",  // S_CHAMPION
    "wischen: Regionen",  // S_GYMS_HINT
    "Erst alle 8 Orden holen",  // S_LEAGUE_LOCKED
    "Heute schon versucht",  // S_GYM_TRIED
    "Hol erst den Orden davor",  // S_GYM_NEED_BADGE
    "Braucht 2 auf der Farm",  // S_NEED_FARM2
    "Top Vier",  // S_ELITE
    "Champ",  // S_CHAMP_ROLE
    "ANTRETEN",  // S_CHALLENGE
    "REVANCHE",  // S_REMATCH
    "NIMM 2",  // S_PICK_TWO
    "WEITER",  // S_NEXT
    "TEAM",  // S_LINEUP
    "Tipp eigene: tauschen",  // S_LINEUP_HINT
    "START",  // S_START
    "%s  Runde %u/3",  // S_ROUND_FMT
    "Gewonnen!",  // S_ROUND_WON
    "Verloren",  // S_ROUND_LOST
    "tippen: weiter",  // S_TAP_NEXT
    "%s erhalten!",  // S_GOT_BADGE_FMT
    "Dazu: %s",  // S_ALSO_GOT_FMT
    "Verloren. Morgen nochmal",  // S_GYM_LOST
    "CHAMP!",  // S_LEAGUE_WON
    "Liga vorbei. Morgen nochmal",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Feuer",  // S_TY_FIRE
    "Wasser",  // S_TY_WATER
    "Pflanze",  // S_TY_GRASS
    "Elektro",  // S_TY_ELECTRIC
    "Eis",  // S_TY_ICE
    "Kampf",  // S_TY_FIGHTING
    "Gift",  // S_TY_POISON
    "Boden",  // S_TY_GROUND
    "Flug",  // S_TY_FLYING
    "Psycho",  // S_TY_PSYCHIC
    "K\204fer",  // S_TY_BUG
    "Gestein",  // S_TY_ROCK
    "Geist",  // S_TY_GHOST
    "Drache",  // S_TY_DRAGON
    "Unlicht",  // S_TY_DARK
    "Stahl",  // S_TY_STEEL
    "Fee",  // S_TY_FAIRY
    "%u Orden",  // S_BADGES_TOTAL_FMT
    "SPASS",  // S_HUB_FUN
    "Angeln, Garten, Mine",  // S_HUB_FUN_HINT
    "SPASS  %ld",  // S_FUN_TITLE_FMT
    "GARTEN",  // S_FUN_GARDEN
    "ANGELN",  // S_FUN_FISH
    "MINE",  // S_FUN_MINE
    "SCH\216TZE",  // S_FUN_QUEST
    "Pflanze K\204fer Boden Gift Fee",  // S_NEED_GARDEN
    "Braucht Wasser Eis Drache",  // S_NEED_FISH
    "Braucht Gestein Stahl Kampf Feuer",  // S_NEED_MINE
    "Normal Flug Elektro Psy Geist Unlicht",  // S_NEED_QUEST
    "%u passen",  // S_FUN_WHO_FMT
    "%u Pkt.",  // S_PTS_COST_FMT
    "Schach: doppeltes Gl\201ck!",  // S_LUCK_WON
    "Schach gespielt: +1 Beute",  // S_LUCK_PLAYED
    "Schach bringt Gl\201ck",  // S_LUCK_NONE
    "WER GEHT?",  // S_WHO_GOES
    "Auf Schatzsuche",  // S_AWAY
    "noch %u Min.",  // S_MIN_LEFT_FMT
    "noch %u Std.",  // S_HOURS_LEFT_FMT
    "%u reif",  // S_RIPE_FMT
    "Zur\201ck! Abholen",  // S_QUEST_BACK
    "PFLANZEN",  // S_PLANT
    "GIESSEN",  // S_WATER
    "ERNTE",  // S_REAP
    "Gegossen",  // S_WATERED
    "Reif!",  // S_RIPE
    "Uhrzeit fehlt noch",  // S_TIME_UNSET
    "WERFEN",  // S_CAST
    "Warte auf Biss...",  // S_WAIT_BITE
    "Jetzt! Tipp!",  // S_BITE
    "Super Fang!",  // S_GREAT_CATCH
    "Nur ein Kleiner",  // S_SMALL_CATCH
    "GRABEN",  // S_DIG
    "Stein antippen!",  // S_TAP_ROCK
    "LOSGEHEN",  // S_GO_OUT
    "In 1 Std. zur\201ck",  // S_BACK_IN_HOUR
    "ABHOLEN",  // S_CLAIM
    "Schon jemand unterwegs",  // S_QUEST_BUSY
    "Erhalten",  // S_LOOT
    "KRAFTFRUCHT",  // S_ITEM_FRUIT_STA
    "AUSD.FRUCHT",  // S_ITEM_FRUIT_RES
    "TEMPOFRUCHT",  // S_ITEM_FRUIT_VIT
    "GOLDFRUCHT",  // S_ITEM_FRUIT_GOLD
    "FISCH",  // S_ITEM_FISH
    "PERLE",  // S_ITEM_PEARL
    "MEGA-SPLITTER",  // S_ITEM_SHARD
    "WASSER-EI",  // S_ITEM_EGG_WATER
    "FOSSIL-EI",  // S_ITEM_EGG_FOSSIL
    "Heute satt: nur ein Snack",  // S_FRUIT_FULL
    "10 Splitter = 1 Mega-Stein",  // S_SHARD_AUTO
    "KRA +3",  // S_FRUIT_STA_UP
    "AUS +3",  // S_FRUIT_RES_UP
    "INI +3",  // S_FRUIT_VIT_UP
    "Alles +3, so froh!",  // S_FRUIT_GOLD_UP
    "So froh!",  // S_PEARL_HAPPY
    "Mmh, so satt!",  // S_FISH_YUM
    "FARM",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "LADEN",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Stark in: %s, %s",  // S_GOOD_AT_FMT
    "KP %u  ANG %u  VER %u  INI %u",  // S_BASE_FMT
    "KRA %u  AUS %u  INI %u",  // S_TRAIN_FMT
    "Probier andere Partner,",  // S_GYM_TIP1
    "oder trainier mit Obst",  // S_GYM_TIP2
    "Orden",  // S_ST_BADGES
    "Ligatitel",  // S_ST_CHAMP
    "Spa\341-Funde",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "F\201r %u Pkt kaufen?",  // S_BUY_FOR_FMT
    "%u Pkt. zahlen?",  // S_SPEND_Q_FMT
    "PUNKTE  %ld",  // S_BOOK_FMT
    "Diese Woche",  // S_THIS_WEEK
    "Schach +%u (%u Siege)",  // S_BOOK_CHESS_FMT
    "Schritte +%u  Sonst +%u",  // S_BOOK_IN_FMT
    "Shop -%u  Spa\341 -%u",  // S_BOOK_OUT_FMT
    "Letzte Woche: +%u  -%u",  // S_BOOK_LAST_FMT
    "Die meisten Punkte vom Schach!",  // S_BOOK_CHESS_TOP
    "Spiel Schach f\201r mehr Punkte",  // S_BOOK_MORE_CHESS
    "LETZTE WOCHE",  // S_WEEK_BANNER
    "Schach +%u, Ausgaben %u",  // S_WEEK_SUM_FMT
    "EISHOCKEY",  // S_HOCKEY_BANNER
    "Heute %u Min., +%u Pkt.",  // S_HOCKEY_FMT
    "Heute %u Min. (Max. erreicht)",  // S_HOCKEY_MAX_FMT
    "FREUNDE",  // S_HUB_LINK
    "Ger\204te nebeneinander",  // S_HUB_LINK_HINT
    "Suche Freunde...",  // S_LINK_WAITING
    "Noch niemand da",  // S_LINK_NOBODY
    "Tippen: befreunden",  // S_LINK_TAP
    "Freund, verbunden",  // S_LINK_FRIEND_OK
    "Freund",  // S_LINK_FRIEND
    "Neu koppeln",  // S_LINK_REPAIR
    "Zu weit",  // S_LINK_FAR
    "Braucht Update",  // S_LINK_UPDATE
    "Trainer von %s",  // S_LINK_ASK_FMT
    "Freunde sein?",  // S_LINK_ASK2
    "m\224chte Freunde sein",  // S_LINK_ASKED2
    "Warte auf JA...",  // S_LINK_WAIT_YES
    "Beide Codes gleich?",  // S_LINK_CODE_HINT
    "Befreundet mit %s!",  // S_LINK_DONE_FMT
    "Hat nicht geklappt, nochmal",  // S_LINK_FAIL
    "Sie sagten Nein",  // S_LINK_SAID_NO
    "Neu koppeln?",  // S_LINK_REPAIR_Q
    "Freundesliste ist voll",  // S_LINK_FULL
    "SPIELEN",  // S_FR_PLAY
    "Zusammen herumh\201pfen",  // S_FR_PLAY_SUB
    "GEBEN",  // S_FR_GIFT
    "Aus dem Beutel",  // S_FR_GIFT_SUB
    "RENNEN",  // S_FR_RACE
    "Turnier-Sportarten",  // S_FR_RACE_SUB
    "ARENA",  // S_FR_GYM
    "Du 2 + Freund 1",  // S_FR_GYM_SUB
    "FOTOS",  // S_FR_PHOTO
    "%u bisher",  // S_FR_PHOTO_SUB_FMT
    "Freund braucht Update",  // S_FR_OLD
    "Tippt beide euer Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Abklatschen!",  // S_FR_HIFIVE
    "Was schenken?",  // S_FR_GIFT_PICK
    "Dein Beutel ist leer",  // S_FR_GIFT_EMPTY
    "Verschenken?",  // S_FR_GIFT_Q
    "Warte auf Antwort...",  // S_FR_GIFT_WAIT
    "%s schenkt dir",  // S_FR_GIFT_IN_FMT
    "%s. Annehmen?",  // S_FR_GIFT_IN2_FMT
    "Geschenk ist da!",  // S_FR_GIFT_SENT
    "Abgelehnt: wieder im Beutel",  // S_FR_GIFT_BACK
    "+1 %s!",  // S_FR_GIFT_GOT_FMT
    "%s will ein Rennen",  // S_FR_RACE_IN_FMT
    "%s will zur Arena",  // S_FR_GYM_IN_FMT
    "%s - los?",  // S_FR_GO_Q_FMT
    "Warte auf deinen Freund...",  // S_FR_WAIT_FRIEND
    "Freund hat keine Zeit",  // S_FR_BUSY
    "Das Pok\202mon kann jetzt nicht",  // S_FR_CANT
    "Dein Freund ist weg",  // S_FR_GONE
    "Nimm 1 von der Farm",  // S_PICK_ONE
    "Teamsieg!",  // S_FR_WON
    "Diesmal verloren",  // S_FR_LOST
    "Noch keine Fotos",  // S_FR_NO_PHOTOS
    "Rennt!",  // S_FR_RUN
    "Fangen!",  // S_FR_CATCH
    "Tanzt!",  // S_FR_DANCE
    "TREFFEN",  // S_LINK_TITLE
    "Treffen und Post",  // S_HUB_FRIENDS_SUB
    "Besuch, Karte, Paket",  // S_ML_READY
    "Erst einmal treffen",  // S_ML_NEED_MEET
    "Noch kein Freund",  // S_ML_NO_FRIENDS
    "JETZT SYNC",  // S_ML_SYNC
    "Sync gleich",  // S_ML_SYNCING
    "BESUCH",  // S_ML_VISIT
    "Schick deinen Partner",  // S_ML_VISIT_SUB
    "POSTKARTE",  // S_ML_CARD
    "Ein Bote bringt sie",  // S_ML_CARD_SUB
    "PAKET",  // S_ML_GIFT
    "%u unterwegs",  // S_ML_ONWAY_FMT
    "W\204hle einen Boten",  // S_ML_PICK_MSGR
    "Was schreiben?",  // S_ML_PICK_PHRASE
    "W\204hle ein Bild",  // S_ML_PICK_STICKER
    "%s bringt es hin",  // S_ML_CARRIES_FMT
    "Abschicken?",  // S_ML_SEND_Q
    "%s besuchen?",  // S_ML_VISIT_Q_FMT
    "Gesendet! Kommt beim n\204chsten Sync",  // S_ML_SENT
    "Zu viel Post, warte kurz",  // S_ML_FULL
    "Genug Besuche heute",  // S_ML_LIMIT
    "Von %s:",  // S_ML_FROM_CARD_FMT
    "%s schickt dir:",  // S_ML_FROM_GIFT_FMT
    "%s schickt %s zu Besuch!",  // S_ML_VISITED_FMT
    "Ein Geschenk ist zur\201ck im Beutel",  // S_ML_BACK
    "Tippen: \224ffnen",  // S_ML_TAP
    "Hallo!",  // S_PH_HELLO
    "Fehlst mir!",  // S_PH_MISS
    "Spielen wir!",  // S_PH_PLAY
    "Bis morgen!",  // S_PH_TOMORROW
    "Guten Morgen!",  // S_PH_MORNING
    "Tr\204um sch\224n!",  // S_PH_DREAMS
    "Danke sch\224n!",  // S_PH_THANKS
    "Du schaffst das!",  // S_PH_CHEER
    "Frohen Geburtstag!",  // S_PH_BIRTHDAY
    "Toller Tag heute!",  // S_PH_HAPPY
    "Heute Schach gewonnen!",  // S_PH_CHESS
    "Entwicklung geschafft!",  // S_PH_EVOLVED
    "BACKUP",  // S_BACKUP
    "SPEICHERN",  // S_BK_SAVE
    "Neues Backup machen?",  // S_BK_SAVE_Q
    "Backup fertig",  // S_BK_SAVED
    "Backup-Fehler",  // S_BK_FAIL
    "BELOHNUNG",  // S_REWARD_BANNER
    "+%u Pkt. (heute %u)",  // S_REWARD_FMT
    "Hockey +%u  Belohnung +%u",  // S_BOOK_EXTRA_FMT
    "Im Schlaf keine Entwicklung",  // S_EVO_ASLEEP
    "Die n\204chste Form ist auf der Farm",  // S_EVO_FARM
    "Stadt ge\204ndert",  // S_PLACE_OK
    "Stadt unbekannt",  // S_PLACE_BAD
    "AUSDAUERTRANK",  // S_ITEM_POTION_END
    "LAUT",  // S_VOL_HIGH
    "MITTEL",  // S_VOL_MED
    "LEISE",  // S_VOL_LOW
    "%uh %umin bis Lv.%u",  // S_NEXT_LVL_H_FMT
    "Erst WI-FI einrichten",  // S_ML_NO_WIFI
    "Registriere 10 Pok\202mon aus",  // S_UNLOCK_EASY_HINT
    "MINZE",  // S_ITEM_MINT
    "Eins ist schon auf der Farm",  // S_FARM_HAS_ONE
    "TAUSCHEN",  // S_FR_TRADE
    "Farm-Pok\202mon tauschen",  // S_FR_TRADE_SUB
    "%s will tauschen:",  // S_FR_TRADE_IN_FMT
    "Tauschen!",  // S_FR_TRADE_GO
    "Du bekommst %s!",  // S_FR_TRADE_GOT_FMT
    "Diesmal kein Tausch",  // S_FR_TRADE_NO
    "%s hat es schon",  // S_FR_TRADE_HAS_FMT
    "W\204hle ein anderes",  // S_FR_TRADE_SAME
    "SCHILLER-BONBON",  // S_ITEM_SHINY_CANDY
    "%s schillert jetzt!",  // S_SHINY_NOW_FMT
    "Keine Schillerfarben",  // S_NO_SHINY_ART
    "Einladen",  // S_G_INVITE
    "Bereit zum Einladen",  // S_G_READY
    "%s: bis %u Uhr",  // S_G_WAIT_FMT
    "Warte auf %s",  // S_G_LATE_FMT
    "%s ist zu Gast",  // S_G_STAYING_FMT
    "%s kommt sp\204ter",  // S_G_DECLINED_FMT
    "Wieder in %u Std.",  // S_G_AGAIN_FMT
    "%s unterwegs",  // S_G_TRAVEL_FMT
    "%s: noch %u Std.",  // S_G_AT_FMT
    "%s ist bei %s",  // S_G_AWAY_FMT
    "Ein ganzer Tag",  // S_G_STAY
    "\232bernachten",  // S_G_NIGHT
    "Ein Arbeitstag",  // S_G_WORK
    "Heute %u Uhr zur\201ck",  // S_G_TODAY_FMT
    "Morgen %u Uhr zur\201ck",  // S_G_TOMORROW_FMT
    "\232bermorgen um %u Uhr zur\201ck",  // S_G_LATER_FMT
    "Ab %u Uhr",  // S_G_FROM_FMT
    "%s einladen?",  // S_G_ASK_FMT
    "%s l\204dt dein Pok\202mon ein!",  // S_G_INVITED_FMT
    "Ausw\204hlen",  // S_G_PICK
    "N\204chstes Mal",  // S_G_NEXT_TIME
    "%s zu %s schicken?",  // S_G_GO_FMT
    "Neuen Partner w\204hlen",  // S_G_NEW_COMP
    "Partner vom Hof n\224tig",  // S_G_NEED_COMP
    "Von %s kommt %s zu Besuch!",  // S_GS_WELCOME
    "Tsch\201ss!",  // S_GS_BYE
    "Ich warte auf einen Freund",  // S_GS_WAIT
    "Bin wieder da!",  // S_GS_BACK
    "Wir haben %u Tore erzielt!",  // S_GS_GOALS
    "Kleine Betten mit Nachtlicht!",  // S_GS_BEDS
    "Wir haben %u Steine gelegt!",  // S_GS_BRICKS
    "Teamgeschenk: %s",  // S_COOP_GIFT_FMT
    "Heute keine Geschenke mehr",  // S_COOP_GIFT_DONE
    "Hier hast du schon gewonnen",  // S_COOP_HAD
    "NATUR",  // S_VIEW_SCENE
    "GARTEN",  // S_VIEW_YARD
    "Noch fremd",  // S_REL_STRANGER
    "Bekannte",  // S_REL_KNOWN
    "Gute Freunde",  // S_REL_FRIEND
    "Unzertrennlich",  // S_REL_CLOSE
    "HINLEGEN",  // S_NEST_PUT
    "Tage \201brig: %u",  // S_NEST_DAYS_FMT
    "Fertig! Tippe aufs Ei",  // S_NEST_READY
    "Es liegen schon 3 Eier",  // S_NEST_FULL
    "\231ffne erst eine Region",  // S_NEST_LOCKED
    "Du hast ein Ei gefunden!",  // S_NEST_FOUND
    "Ein Tag weniger warten",  // S_NEST_POTION
    "Nur eine pro Ei und Tag",  // S_NEST_TODAY
    "Tipp mich",  // S_NEST_TAP
    "Kein Ei im Garten",  // S_NEST_NONE
    "Welches Ei?",  // S_NEST_WHICH
    "Aufwecken?",  // S_NEST_WAKE
    "Das letzte bleibt",  // S_NEST_LAST
    "Dieses Ei \224ffnen?",  // S_NEST_OPEN
    "Alle da",  // S_NEST_NONEW
    "3 Eier f\201r dich!",  // S_NEST_GIFT
    "In deinem Beutel",  // S_NEST_BAG
    "Eier warten",  // S_NEST_ROW
    "NEU!",  // S_HATCH_NEW
    "H\204ufig",  // S_RAR_COMMON
    "Selten",  // S_RAR_RARE
    "Legend\204r",  // S_RAR_LEGEND
    "Baby geht auf die Farm",  // S_HATCH_FARM
    "%s ist schon dort",  // S_HATCH_WHY_FMT
    "Nach Hause gehen?",  // S_TRIP_HOME_Q
    "Der Weg dauert einen Tag",  // S_TRIP_DAY
    "Morgen um 7 Uhr daheim",  // S_TRIP_TMRW
    "Heute um 7 Uhr daheim",  // S_TRIP_TODAY
    "HEIM",  // S_TRIP_HOME
    "BLEIBEN",  // S_TRIP_STAY
    "Auf dem Heimweg",  // S_TRIP_GOING
    "REISEN",  // S_TRIP_KEEP
    "Auf Reisen gehen?",  // S_TRIP_GO_Q
    "Jeden Tag ein neuer Ort",  // S_TRIP_GO_HINT
    "Die Reisekarten fehlen",  // S_TRIP_NO_MAPS
    "Karten sind veraltet",  // S_TRIP_OLD_MAPS
    "Angekommen!",  // S_TRIP_HERE
    "Wieder zu Hause!",  // S_TRIP_BACK
    "Klar",  // S_SKY_CLEAR
    "Wolkig",  // S_SKY_CLOUDY
    "Nebel",  // S_SKY_FOG
    "Regen",  // S_SKY_RAIN
    "Schnee",  // S_SKY_SNOW
    "Gewitter",  // S_SKY_STORM
    "Tag",  // S_SKY_DAY
    "Abend",  // S_SKY_DUSK
    "Nacht",  // S_SKY_NIGHT
    "Morgen",  // S_SKY_DAWN
    "Neuer Stempel!",  // S_STAMP_NEW
    "Diesen Stempel hast du",  // S_STAMP_HAD
    "KARTENBUCH",  // S_HUB_MAPBOOK
    "Stempel %u",  // S_STAMPS_TOTAL_FMT
    "Stempel %u/%u",  // S_MAP_STAMPS_FMT
    "Noch nicht offen",  // S_MAP_LOCKED
    "Keine Postkarten",  // S_MAP_NO_CARDS
    "tipp: Postkarten",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "NATUR, wenn Eier aufgehen",  // S_VIEW_EGGS
    "Erst heim, dann NATUR",  // S_VIEW_TRIP
    "Pr\201f die SD-Karte",  // S_TRIP_CHECK_SD
    "SD-Karte rein, neu starten",  // S_TRIP_RESTART
    "Reisekarten %d/%d",  // S_TRIP_PACKS
    "%s fehlt",  // S_TRIP_MISSING
    "%s ist veraltet",  // S_TRIP_UPDATE
    "Keins mehr",  // S_NONE
    "Heute satt",  // S_FRUIT_FULL_FARM
    "STIMME",  // S_VZ_TITLE
    "Halten und reden",  // S_VZ_HOLD
    "Loslassen = fertig",  // S_VZ_REC
    "L\204nger halten",  // S_VZ_SHORT
    "Tippen zum H\224ren",  // S_VZ_TAP
    "Nochmal",  // S_VZ_AGAIN
    "Senden",  // S_VZ_SEND
    "Letzte Nachricht",  // S_VZ_LAST
    "Schalte den Ton an",  // S_VZ_MUTE
    "Mikrofon defekt",  // S_VZ_NOMIC
    "Stimme von %s",  // S_VZ_FROM_FMT
    "Ich: %s",  // S_ME_FMT
    "MEIN NAME:",  // S_MY_NAME
    "SPITZNAME:",  // S_NICK
    "OK! Freunde sehen ihn",  // S_NAME_SAVED
    "Nicht gespeichert",  // S_NAME_FAIL
    "Spielzeit",  // S_PT_TITLE
    "Elterncode w\204hlen",  // S_PT_CHOOSE
    "Nochmal eingeben",  // S_PT_AGAIN
    "Elterncode",  // S_PT_CODE
    "Codes passen nicht",  // S_PT_MISMATCH
    "Falscher Code",  // S_PT_WRONG
    "Warte eine Minute",  // S_PT_WAIT
    "Anderen Code w\204hlen",  // S_PT_OTHER
    "Spielen",  // S_PT_PLAY
    "Pause",  // S_PT_REST
    "Sofort Pause",  // S_PT_NOW
    "START",  // S_PT_START
    "STOPP",  // S_PT_STOP
    "Code \204ndern",  // S_PT_CHG
    "Timer gestartet",  // S_PT_STARTED
    "Timer aus",  // S_PT_STOPPED
    "Code gespeichert",  // S_PT_CODE_OK
    "Noch 5 Minuten",  // S_PT_WARN5
    "Noch 1 Minute",  // S_PT_WARN1
    "Ruhezeit",  // S_PT_REST_TITLE
    "Zur\201ck in %u Min.",  // S_PT_BACK_M_FMT
    "Zur\201ck in %uh %um",  // S_PT_BACK_HM_FMT
    "Zur\201ck in %u Std.",  // S_PT_BACK_H_FMT
    "Weiter geht's!",  // S_PT_DONE
    "%uh %um",  // S_PT_HM_FMT
  },
  // ---------------- IT ----------------
  {
    "Si evolve!",  // S_EVOLVING
    "Gnam gnam!",  // S_EATING
    "Gli piace!",  // S_LIKES
    "Ha fame!",  // S_HUNGRY
    "Vuole un bagno!",  // S_NEEDS_BATH
    "Esausto...",  // S_EXHAUSTED
    "Triste...",  // S_SAD
    "Un po' cicciotto...",  // S_CHUBBY
    "E' SHINY!!",  // S_IS_SHINY
    "E' felice",  // S_HAPPY
    "GRAZIE! Ci vediamo al ranch",  // S_FAREWELL
    "E' scappato...",  // S_RUNAWAY
    "Ciao! Saluta",  // S_GOODBYE
    "UOVO",  // S_EGG_HDR
    "Uovo leggendario!?",  // S_EGG_LEGEND
    "Uovo raro!",  // S_EGG_RARE
    "Tocca l'uovo...",  // S_EGG_TOUCH
    "Si muove!",  // S_EGG_MOVES
    "Ci siamo quasi!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "Liberare %s?",  // S_RELEASE_FMT
    "SI",  // S_YES
    "NO",  // S_NO
    "OPZIONI",  // S_SET_TIME
    "scorri su: torna",  // S_CLOCK_CANCEL
    "Lingua",  // S_LANG_LABEL
    "MEDAGLIA!",  // S_MEDAL_BANNER
    "GRANDE!",  // S_GREAT
    "SERIE %u GIORNI!",  // S_STREAK_DAYS_FMT
    "SERIE %u  rec %u",  // S_STREAK_FMT
    "LEG",  // S_VIN
    "ETA %lu giorni",  // S_INFO_FMT
    "tocca il nome: rinomina",  // S_RENAME_HINT
    "ABILITA",  // S_BATTLE
    "FOR",  // S_STAT_ATK
    "RES",  // S_STAT_DEF
    "VEL",  // S_STAT_SPE
    "PES",  // S_STAT_WGT
    "MEDAGLIE %d/%d",  // S_MEDALS_FMT
    "tocca: indietro",  // S_BACK
    "NOME:",  // S_NAME
    "tocca: torna",  // S_DETAIL_BACK
    "CIB",  // S_BAR_FOOD
    "GIO",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "IGI",  // S_BAR_HYG
    "PROGRESSI",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u min per Lv.%u",  // S_NEXT_LVL_FMT
    "EVOLUZIONE",  // S_EVO_LABEL
    "Forma finale",  // S_FINAL_FORM
    "Pronto a evolvere!",  // S_EVO_READY
    "Tutto a 40 per evolvere",  // S_EVO_BLOCKED
    "Evolve tra %ug %uh",  // S_EVO_IN_FMT
    "Disattenzioni: %u",  // S_MISTAKES_FMT
    "AUD ON",  // S_SND_ON
    "AUD OFF",  // S_SND_OFF
    "EVOLVI",  // S_EVO_TAP
    "%s vuole riposarsi",  // S_FAREWELL_BTN
    "%s si sente abbandonato...",  // S_RUNAWAY_BTN
    "Evolvere?",  // S_EVO_Q
    "Mantieni forma",  // S_EVO_KEEP
    "Mandarlo al ranch?",  // S_FAR_Q
    "Al ranch",  // S_FAR_GO
    "Restare insieme",  // S_FAR_STAY
    "Scegli l'iniziale",  // S_CHOOSE_STARTER
    "Senza sprite",  // S_NO_SPRITES
    "Caricali sulla SD",  // S_LOAD_SPRITES
    "Sta male...",  // S_SICK
    "Tieni",  // S_COLLECT
    "Libera",  // S_RELEASE
    "RANCH %u",  // S_FARM_FMT
    "Il ranch \212 vuoto",  // S_FARM_EMPTY
    "Scambia",  // S_SWAP
    "Prima schiudi l'uovo",  // S_HATCH_FIRST
    "Si va al ranch!",  // S_TO_FARM
    "Serve una scheda SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNIMA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "NEGOZIO  %ld",  // S_SHOP_FMT
    "ZAINO",  // S_BAG
    "DOLCETTO",  // S_ITEM_CANDY
    "MEDICINA",  // S_ITEM_MEDICINE
    "POZIONE FOR",  // S_ITEM_POTION_STR
    "POZIONE VEL",  // S_ITEM_POTION_SPD
    "AMULETO",  // S_ITEM_SHINY_CHARM
    "UOVO",  // S_ITEM_EGG_COMMON
    "UOVO RARO",  // S_ITEM_EGG_RARE
    "UOVO LEGGENDA",  // S_ITEM_EGG_LEGEND
    "Comprato!",  // S_BOUGHT
    "Non bastano i punti",  // S_NO_POINTS
    "Finito - al negozio",  // S_NONE_LEFT
    "Fatto!",  // S_USED
    "Gi\205 al massimo",  // S_MAXED
    "Sta bene",  // S_NOT_SICK
    "Per il prossimo uovo",  // S_CHARM_AUTO
    "Senza Pok\202mon",  // S_NO_PARTNER
    "Scegli un uovo",  // S_PICK_EGG
    "NEGOZIO",  // S_GO_SHOP
    "%u partite %u vinte",  // S_REPORT_FMT
    "+%ld punti",  // S_REPORT_PTS_FMT
    "Nuovo record!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Telefono: Wi-Fi TamaPoke",  // S_WIFI_HINT1
    "apri 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi salvato",  // S_WIFI_SAVED
    "Carico partite...",  // S_SYNCING
    "Sinc. fallita",  // S_SYNC_FAIL
    "Buon anno!",  // S_HOL_NEWYEAR
    "Buon Capodanno lunare!",  // S_HOL_CNY
    "Festa delle Lanterne!",  // S_HOL_LANTERN
    "Buon San Valentino!",  // S_HOL_VALENTINE
    "Buona Pasqua!",  // S_HOL_EASTER
    "Festa della mamma!",  // S_HOL_MOTHER
    "Festa delle Barche Drago!",  // S_HOL_DRAGONBOAT
    "Festa del pap\205!",  // S_HOL_FATHER
    "Festa del Canada!",  // S_HOL_CANADA
    "Festa di met\205 autunno!",  // S_HOL_MIDAUTUMN
    "Buon Ringraziamento!",  // S_HOL_THANKSGIVING
    "Buon Halloween!",  // S_HOL_HALLOWEEN
    "Buon Natale!",  // S_HOL_CHRISTMAS
    "Buon compleanno %s!",  // S_HOL_BIRTHDAY
    "%s COMPLETATO!",  // S_REGION_DONE_FMT
    "+%d punti  Uovo shiny!",  // S_REGION_REWARD_FMT
    "LEGGENDA SHINY",  // S_ITEM_EGG_REGION
    "Adora la pioggia!",  // S_WX_LIKE_RAIN
    "Odia la pioggia...",  // S_WX_HATE_RAIN
    "Neve! Evviva!",  // S_WX_LIKE_SNOW
    "Brr... che freddo",  // S_WX_COLD
    "Che bel sole!",  // S_WX_LIKE_SUN
    "PASSI OGGI %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Nessun ricordo",  // S_ALBUM_EMPTY
    "A riposo al ranch",  // S_END_FAREWELL
    "Scappato",  // S_END_RUNAWAY
    "Liberato",  // S_END_RELEASE
    "Al ranch",  // S_END_FARM
    "Tranquillo",  // S_NAT_EASY
    "Goloso",  // S_NAT_GLUTTON
    "Giocoso",  // S_NAT_PLAYFUL
    "Pulito",  // S_NAT_TIDY
    "Pigro",  // S_NAT_LAZY
    "Buongiorno!",  // S_SAY_MORNING
    "Che sonno...",  // S_SAY_NIGHT
    "Voglio una bacca...",  // S_SAY_HUNGRY
    "Un bagnetto?",  // S_SAY_DIRTY
    "Gioca con me!",  // S_SAY_BORED
    "Sono stanco...",  // S_SAY_TIRED
    "Hai vinto %u partite!",  // S_SAY_CHESS_WIN_FMT
    "Belle partite ieri!",  // S_SAY_CHESS_PLAYED
    "Ti adoro, %s!",  // S_SAY_LOVE
    "Ciao!",  // S_SAY_HI
    "Il pancino brontola",  // S_SAY_GLUTTON
    "Giochiamo!",  // S_SAY_PLAYFUL
    "Mi piace stare pulito",  // S_SAY_TIDY
    "Ancora cinque minuti",  // S_SAY_LAZY
    "Che bella giornata",  // S_SAY_EASY
    "Fiocco",  // S_ACC_BOW
    "Fiore",  // S_ACC_FLOWER
    "Basco",  // S_ACC_CAP
    "Capp. strega",  // S_ACC_WITCH
    "Cilindro",  // S_ACC_TOPHAT
    "Corona",  // S_ACC_CROWN
    "ACCESSORI",  // S_ACCESSORIES
    "COMPRATO",  // S_OWNED
    "INDOSSATO",  // S_WEARING
    "Indossato!",  // S_PUT_ON
    "Tolto",  // S_TAKE_OFF
    "%s \212 in visita!",  // S_VISIT_FMT
    "Nessun backup",  // S_NO_BACKUP
    "Ripristinare il backup?",  // S_RESTORE_Q
    "Ripristino...",  // S_RESTORING
    "Che bello~",  // S_SAY_STROKE
    "RACCOLTO!",  // S_HARVEST
    "+%u punti",  // S_HARVEST_PTS_FMT
    "Ehehe~",  // S_SAY_HEAD
    "Ih ih ih!",  // S_SAY_BELLY
    "Ahah, che solletico!",  // S_SAY_TICKLE
    "Ehi, smettila!",  // S_SAY_ANNOYED
    "Uiii!",  // S_SAY_SPIN
    "Buono!",  // S_SAY_YUM
    "Che gioia!",  // S_SAY_FUN
    "*stiracchio*",  // S_SAY_STRETCH
    "Ho preso la medicina!",  // S_SAY_SELFMED
    "POZIONE UOVO",  // S_ITEM_POTION_HATCH
    "Non serve ora",  // S_CANT_USE
    "BLOCCATA",  // S_REGION_LOCKED
    "Registra i Pok\202mon delle uova di",  // S_UNLOCK_HINT
    "NUOVA REGIONE!",  // S_REGION_UNLOCK
    "si stanca %u%% in meno",  // S_FX_STA_FMT
    "si annoia %u%% in meno",  // S_FX_VIT_FMT
    "si ammala %u%% in meno",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DOM",  // S_WD_0
    "LUN",  // S_WD_1
    "MAR",  // S_WD_2
    "MER",  // S_WD_3
    "GIO",  // S_WD_4
    "VEN",  // S_WD_5
    "SAB",  // S_WD_6
    "DATI",  // S_STATS
    "Cresciuti",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regioni aperte",  // S_ST_UNLOCKED
    "Regioni finite",  // S_ST_DONE
    "Miglior serie",  // S_ST_STREAK
    "Medaglie",  // S_ST_MEDALS
    "Passi",  // S_ST_STEPS
    "Punti scacchi",  // S_ST_CHESS
    "Ranch",  // S_ST_FARM
    "tocca: apri",  // S_TAP_OPEN
    "AGGIORNA",  // S_SYNC_NOW
    "Niente di nuovo",  // S_SYNC_NONE
    "e il nome chess.com",  // S_WIFI_HINT3
    "Metti nome chess.com in WI-FI",  // S_NEED_CHESS
    "10.000 passi! +10 punti",  // S_SAY_STEP_BONUS
    "ATTIVITA",  // S_HUB_TITLE
    "TORNEO",  // S_HUB_SPORTS
    "Vinci una Megapietra",  // S_HUB_SPORTS_HINT
    "Dorme...",  // S_ASLEEP
    "scorri a dx: indietro",  // S_SWIPE_R_BACK
    "MEGAPIETRA",  // S_ITEM_MEGA_STONE
    "MEGA %s%s",  // S_MEGA_NAME_FMT
    "Nessuna Mega",  // S_MEGA_NO_FORM
    "E' gi\205 Mega",  // S_MEGA_ALREADY
    "MEGAEVOLUTO!",  // S_SAY_MEGA
    "Tornato normale",  // S_SAY_MEGA_END
    "CORSA 100m",  // S_EV_SPRINT
    "OSTACOLI",  // S_EV_HURDLES
    "NUOTO 50m",  // S_EV_SWIM
    "SALTO LUNGO",  // S_EV_LONGJUMP
    "SALTO ALTO",  // S_EV_HIGHJUMP
    "Serve velocit\205",  // S_HOW_SPRINT
    "Velocit\205 e salto",  // S_HOW_HURDLES
    "Velocit\205 e fiato",  // S_HOW_SWIM
    "Forza e velocit\205",  // S_HOW_LONGJUMP
    "Serve forza",  // S_HOW_HIGHJUMP
    "tocca: inizia",  // S_TAP_START
    "VIA!",  // S_GO
    "ORO!",  // S_GOLD
    "ARGENTO",  // S_SILVER
    "BRONZO",  // S_BRONZE
    "Megapietra vinta!",  // S_GOT_STONE
    "Pietra di oggi gi\205 vinta",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s e %s",  // S_VS_FMT
    "Stanchissimo",  // S_TOO_TIRED
    "TU",  // S_YOU
    "Bonus: Elettro/Lotta",  // S_BONUS_SPRINT
    "Bonus: Lotta/Coleottero",  // S_BONUS_HURDLES
    "Bonus: Acqua/Ghiaccio",  // S_BONUS_SWIM
    "Bonus: Lotta/Volante",  // S_BONUS_LONGJUMP
    "Bonus: Volante/Psico",  // S_BONUS_HIGHJUMP
    "Tu +%u%%",  // S_BONUS_UP_FMT
    "Tu -%u%%",  // S_BONUS_DOWN_FMT
    "Nell'erba: ",  // S_GRASS_FOUND
    "Codice passi tel.",  // S_ST_PHONE
    "PESI",  // S_EV_LIFT
    "SCALATA",  // S_EV_CLIMB
    "TUFFI",  // S_EV_DIVE
    "PATTINI",  // S_EV_SKATE
    "FIACCOLA",  // S_EV_TORCH
    "CAMPESTRE",  // S_EV_TRAIL
    "Serve forza",  // S_HOW_LIFT
    "Forza e velocit\205",  // S_HOW_CLIMB
    "Serve tecnica",  // S_HOW_DIVE
    "Serve velocit\205",  // S_HOW_SKATE
    "Serve fiato",  // S_HOW_TORCH
    "Un po' di tutto",  // S_HOW_TRAIL
    "Bonus: Lotta/Acciaio/Roccia",  // S_BONUS_LIFT
    "Bonus: Roccia/Terra/Coleottero",  // S_BONUS_CLIMB
    "Bonus: Acqua/Psico/Volante",  // S_BONUS_DIVE
    "+ Ghiaccio/Folletto",  // S_BONUS_SKATE
    "Bonus: Fuoco/Drago",  // S_BONUS_TORCH
    "Bonus: Buio/Spettro/Veleno",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u punti",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "SFIDE",  // S_GYMS
    "SFIDE %s",  // S_GYMS_TITLE_FMT
    "Medaglie %u/8",  // S_BADGES_FMT
    "LEGA",  // S_LEAGUE
    "CAMPIONE",  // S_CHAMPION
    "scorri: regioni",  // S_GYMS_HINT
    "Prima vinci 8 medaglie",  // S_LEAGUE_LOCKED
    "Gi\205 provato oggi",  // S_GYM_TRIED
    "Vinci la medaglia prima",  // S_GYM_NEED_BADGE
    "Servono 2 al ranch",  // S_NEED_FARM2
    "Superquattro",  // S_ELITE
    "Campione",  // S_CHAMP_ROLE
    "SFIDA",  // S_CHALLENGE
    "RIVINCITA",  // S_REMATCH
    "SCEGLI 2",  // S_PICK_TWO
    "AVANTI",  // S_NEXT
    "SQUADRA",  // S_LINEUP
    "Tocca i tuoi: scambia",  // S_LINEUP_HINT
    "INIZIA",  // S_START
    "%s  Turno %u/3",  // S_ROUND_FMT
    "Hai vinto!",  // S_ROUND_WON
    "Hai perso",  // S_ROUND_LOST
    "tocca: continua",  // S_TAP_NEXT
    "Ecco la %s!",  // S_GOT_BADGE_FMT
    "In pi\227: %s",  // S_ALSO_GOT_FMT
    "Hai perso. Riprova domani",  // S_GYM_LOST
    "CAMPIONE!",  // S_LEAGUE_WON
    "Lega finita. Riprova domani",  // S_LEAGUE_LOST
    "Normale",  // S_TY_NORMAL
    "Fuoco",  // S_TY_FIRE
    "Acqua",  // S_TY_WATER
    "Erba",  // S_TY_GRASS
    "Elettro",  // S_TY_ELECTRIC
    "Ghiac.",  // S_TY_ICE
    "Lotta",  // S_TY_FIGHTING
    "Veleno",  // S_TY_POISON
    "Terra",  // S_TY_GROUND
    "Volante",  // S_TY_FLYING
    "Psico",  // S_TY_PSYCHIC
    "Coleo.",  // S_TY_BUG
    "Roccia",  // S_TY_ROCK
    "Spettro",  // S_TY_GHOST
    "Drago",  // S_TY_DRAGON
    "Buio",  // S_TY_DARK
    "Acciaio",  // S_TY_STEEL
    "Folletto",  // S_TY_FAIRY
    "%u medaglie",  // S_BADGES_TOTAL_FMT
    "GIOCHI",  // S_HUB_FUN
    "Pesca, orto, scavi...",  // S_HUB_FUN_HINT
    "GIOCHI  %ld",  // S_FUN_TITLE_FMT
    "FRUTTETO",  // S_FUN_GARDEN
    "PESCA",  // S_FUN_FISH
    "MINIERA",  // S_FUN_MINE
    "TESORO",  // S_FUN_QUEST
    "Erba Coleot. Terra Veleno Folletto",  // S_NEED_GARDEN
    "Serve Acqua Ghiaccio Drago",  // S_NEED_FISH
    "Serve Roccia Acciaio Lotta Fuoco",  // S_NEED_MINE
    "Norm. Vol. Elettro Psico Spettro Buio",  // S_NEED_QUEST
    "%u adatti",  // S_FUN_WHO_FMT
    "%u punti",  // S_PTS_COST_FMT
    "Scacchi: doppia fortuna!",  // S_LUCK_WON
    "Scacchi giocati: +1 premio",  // S_LUCK_PLAYED
    "Gioca a scacchi: fortuna!",  // S_LUCK_NONE
    "CHI VA?",  // S_WHO_GOES
    "A caccia di tesori",  // S_AWAY
    "Mancano %u min",  // S_MIN_LEFT_FMT
    "Mancano %u h",  // S_HOURS_LEFT_FMT
    "%u maturi",  // S_RIPE_FMT
    "Tornato! Ritira",  // S_QUEST_BACK
    "PIANTA",  // S_PLANT
    "ANNAFFIA",  // S_WATER
    "RACCOLTO",  // S_REAP
    "Annaffiato",  // S_WATERED
    "Maturo!",  // S_RIPE
    "Ora non impostata",  // S_TIME_UNSET
    "LANCIA",  // S_CAST
    "Aspetta il pesce...",  // S_WAIT_BITE
    "Ora! Tocca!",  // S_BITE
    "Bella presa!",  // S_GREAT_CATCH
    "Solo un pesciolino",  // S_SMALL_CATCH
    "SCAVA",  // S_DIG
    "Tocca la roccia!",  // S_TAP_ROCK
    "PARTI",  // S_GO_OUT
    "Torna tra 1 ora",  // S_BACK_IN_HOUR
    "RITIRA",  // S_CLAIM
    "Qualcuno \212 gi\205 fuori",  // S_QUEST_BUSY
    "Hai preso",  // S_LOOT
    "FRUTTO FOR",  // S_ITEM_FRUIT_STA
    "FRUTTO RES",  // S_ITEM_FRUIT_RES
    "FRUTTO VEL",  // S_ITEM_FRUIT_VIT
    "FRUTTO D'ORO",  // S_ITEM_FRUIT_GOLD
    "PESCE",  // S_ITEM_FISH
    "PERLA",  // S_ITEM_PEARL
    "MEGAFRAMMENTO",  // S_ITEM_SHARD
    "UOVO ACQUA",  // S_ITEM_EGG_WATER
    "UOVO FOSSILE",  // S_ITEM_EGG_FOSSIL
    "Pieno per oggi: solo merenda",  // S_FRUIT_FULL
    "10 frammenti = 1 Megapietra",  // S_SHARD_AUTO
    "FOR +3",  // S_FRUIT_STA_UP
    "RES +3",  // S_FRUIT_RES_UP
    "VEL +3",  // S_FRUIT_VIT_UP
    "Tutto +3, che gioia!",  // S_FRUIT_GOLD_UP
    "Felicissimo!",  // S_PEARL_HAPPY
    "Gnam, che sazio!",  // S_FISH_YUM
    "RANCH",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RIPRISTINA",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Forte in: %s, %s",  // S_GOOD_AT_FMT
    "PS %u  ATT %u  DIF %u  VEL %u",  // S_BASE_FMT
    "FOR %u  RES %u  VEL %u",  // S_TRAIN_FMT
    "Prova altri Pok\202mon,",  // S_GYM_TIP1
    "o allena con i frutti",  // S_GYM_TIP2
    "Palestre",  // S_ST_BADGES
    "Titoli Lega",  // S_ST_CHAMP
    "Scoperte",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Compri a %u punti?",  // S_BUY_FOR_FMT
    "Spendi %u punti?",  // S_SPEND_Q_FMT
    "PUNTI  %ld",  // S_BOOK_FMT
    "Questa sett.",  // S_THIS_WEEK
    "Scacchi +%u (vinte %u)",  // S_BOOK_CHESS_FMT
    "Passi +%u  Altro +%u",  // S_BOOK_IN_FMT
    "Spesa -%u  Giochi -%u",  // S_BOOK_OUT_FMT
    "Sett. scorsa: +%u  -%u",  // S_BOOK_LAST_FMT
    "Punti soprattutto dagli scacchi!",  // S_BOOK_CHESS_TOP
    "Gioca a scacchi: pi\227 punti",  // S_BOOK_MORE_CHESS
    "SETT. SCORSA",  // S_WEEK_BANNER
    "Scacchi +%u, spesi %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "%u min oggi, +%u punti",  // S_HOCKEY_FMT
    "%u min oggi (massimo raggiunto)",  // S_HOCKEY_MAX_FMT
    "AMICI",  // S_HUB_LINK
    "Avvicina i TamaPoke",  // S_HUB_LINK_HINT
    "Cerco amici...",  // S_LINK_WAITING
    "Ancora nessuno",  // S_LINK_NOBODY
    "Tocca: amicizia",  // S_LINK_TAP
    "Amico, connesso",  // S_LINK_FRIEND_OK
    "Amico",  // S_LINK_FRIEND
    "Ricollega",  // S_LINK_REPAIR
    "Lontano",  // S_LINK_FAR
    "Da aggiornare",  // S_LINK_UPDATE
    "Chi alleva %s",  // S_LINK_ASK_FMT
    "Fare amicizia?",  // S_LINK_ASK2
    "vuole fare amicizia",  // S_LINK_ASKED2
    "Aspetto il SI...",  // S_LINK_WAIT_YES
    "Uguale su entrambi?",  // S_LINK_CODE_HINT
    "Amicizia con %s!",  // S_LINK_DONE_FMT
    "Non ha funzionato, riprova",  // S_LINK_FAIL
    "Ha detto di no",  // S_LINK_SAID_NO
    "Ricollegare?",  // S_LINK_REPAIR_Q
    "Lista amici piena",  // S_LINK_FULL
    "GIOCA",  // S_FR_PLAY
    "Saltate insieme",  // S_FR_PLAY_SUB
    "REGALO",  // S_FR_GIFT
    "Dal tuo zaino",  // S_FR_GIFT_SUB
    "GARA",  // S_FR_RACE
    "Prove del torneo",  // S_FR_RACE_SUB
    "SFIDA",  // S_FR_GYM
    "Tu 2 + amico 1",  // S_FR_GYM_SUB
    "FOTO",  // S_FR_PHOTO
    "%u finora",  // S_FR_PHOTO_SUB_FMT
    "Amico da aggiornare",  // S_FR_OLD
    "Toccate i vostri Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Batti cinque!",  // S_FR_HIFIVE
    "Che regalo?",  // S_FR_GIFT_PICK
    "Lo zaino \212 vuoto",  // S_FR_GIFT_EMPTY
    "Vuoi regalarlo?",  // S_FR_GIFT_Q
    "Aspetto l'amico...",  // S_FR_GIFT_WAIT
    "%s ti manda",  // S_FR_GIFT_IN_FMT
    "%s. Lo prendi?",  // S_FR_GIFT_IN2_FMT
    "Regalo consegnato!",  // S_FR_GIFT_SENT
    "Non preso: torna nello zaino",  // S_FR_GIFT_BACK
    "Ricevi %s!",  // S_FR_GIFT_GOT_FMT
    "%s vuole gareggiare",  // S_FR_RACE_IN_FMT
    "%s: sfida insieme",  // S_FR_GYM_IN_FMT
    "%s - si va?",  // S_FR_GO_Q_FMT
    "Aspetto il tuo amico...",  // S_FR_WAIT_FRIEND
    "Il tuo amico \212 occupato",  // S_FR_BUSY
    "Il suo Pok\202mon non pu\225 ora",  // S_FR_CANT
    "L'amico \212 andato via",  // S_FR_GONE
    "Scegline 1 dal ranch",  // S_PICK_ONE
    "Vinto insieme!",  // S_FR_WON
    "Perso stavolta",  // S_FR_LOST
    "Nessuna foto",  // S_FR_NO_PHOTOS
    "Corri!",  // S_FR_RUN
    "Prendi!",  // S_FR_CATCH
    "Balla!",  // S_FR_DANCE
    "VICINI",  // S_LINK_TITLE
    "Incontri e posta",  // S_HUB_FRIENDS_SUB
    "Visite, posta, regali",  // S_ML_READY
    "Prima incontratevi",  // S_ML_NEED_MEET
    "Nessun amico",  // S_ML_NO_FRIENDS
    "AGGIORNA",  // S_ML_SYNC
    "Invio tra poco",  // S_ML_SYNCING
    "VISITA",  // S_ML_VISIT
    "Manda il tuo Pok\202mon",  // S_ML_VISIT_SUB
    "CARTOLINA",  // S_ML_CARD
    "Un postino la porta",  // S_ML_CARD_SUB
    "REGALO",  // S_ML_GIFT
    "%u in viaggio",  // S_ML_ONWAY_FMT
    "Scegli il postino",  // S_ML_PICK_MSGR
    "Cosa scrivi?",  // S_ML_PICK_PHRASE
    "Scegli un disegno",  // S_ML_PICK_STICKER
    "%s fa da postino",  // S_ML_CARRIES_FMT
    "Spedire?",  // S_ML_SEND_Q
    "Visitare %s?",  // S_ML_VISIT_Q_FMT
    "Spedito! Arriva al prossimo invio",  // S_ML_SENT
    "Troppa posta, aspetta un po'",  // S_ML_FULL
    "Basta visite per oggi",  // S_ML_LIMIT
    "Da %s:",  // S_ML_FROM_CARD_FMT
    "%s ti manda:",  // S_ML_FROM_GIFT_FMT
    "Da %s: %s ti fa visita!",  // S_ML_VISITED_FMT
    "Un regalo \212 tornato nello zaino",  // S_ML_BACK
    "Tocca: apri",  // S_ML_TAP
    "Ciao!",  // S_PH_HELLO
    "Mi manchi!",  // S_PH_MISS
    "Giochiamo!",  // S_PH_PLAY
    "A domani!",  // S_PH_TOMORROW
    "Buongiorno!",  // S_PH_MORNING
    "Sogni d'oro!",  // S_PH_DREAMS
    "Grazie!",  // S_PH_THANKS
    "Ce la puoi fare!",  // S_PH_CHEER
    "Buon compleanno!",  // S_PH_BIRTHDAY
    "Che bella giornata!",  // S_PH_HAPPY
    "Vinto a scacchi oggi!",  // S_PH_CHESS
    "Ho un Pok\202mon evoluto!",  // S_PH_EVOLVED
    "BACKUP",  // S_BACKUP
    "SALVA ORA",  // S_BK_SAVE
    "Fare un nuovo backup?",  // S_BK_SAVE_Q
    "Backup salvato",  // S_BK_SAVED
    "Backup fallito",  // S_BK_FAIL
    "PREMIO",  // S_REWARD_BANNER
    "+%u punti (%u oggi)",  // S_REWARD_FMT
    "Hockey +%u  Premio +%u",  // S_BOOK_EXTRA_FMT
    "Non evolve mentre dorme",  // S_EVO_ASLEEP
    "La sua evoluzione \212 al ranch",  // S_EVO_FARM
    "Citt\205 salvata",  // S_PLACE_OK
    "Citt\205 non trovata",  // S_PLACE_BAD
    "POZIONE RES",  // S_ITEM_POTION_END
    "ALTO",  // S_VOL_HIGH
    "MEDIO",  // S_VOL_MED
    "BASSO",  // S_VOL_LOW
    "%uh %umin per Lv.%u",  // S_NEXT_LVL_H_FMT
    "Prima imposta il WI-FI",  // S_ML_NO_WIFI
    "Registra 10 Pok\202mon di",  // S_UNLOCK_EASY_HINT
    "MENTA",  // S_ITEM_MINT
    "Ce n'\212 gi\205 uno al ranch",  // S_FARM_HAS_ONE
    "SCAMBIA",  // S_FR_TRADE
    "Pok\202mon del ranch",  // S_FR_TRADE_SUB
    "%s vuole scambiare:",  // S_FR_TRADE_IN_FMT
    "Scambia!",  // S_FR_TRADE_GO
    "Hai ricevuto %s!",  // S_FR_TRADE_GOT_FMT
    "Niente scambio stavolta",  // S_FR_TRADE_NO
    "%s ce l'ha gi\205",  // S_FR_TRADE_HAS_FMT
    "Scegline un altro",  // S_FR_TRADE_SAME
    "CARAMELLA SHINY",  // S_ITEM_SHINY_CANDY
    "%s ora \212 cromatico!",  // S_SHINY_NOW_FMT
    "Niente colori cromatici",  // S_NO_SHINY_ART
    "Invita a casa",  // S_G_INVITE
    "Puoi invitare",  // S_G_READY
    "%s: entro %u:00",  // S_G_WAIT_FMT
    "Aspetto %s",  // S_G_LATE_FMT
    "%s \212 in visita",  // S_G_STAYING_FMT
    "%s: pi\227 tardi",  // S_G_DECLINED_FMT
    "Di nuovo tra %u h",  // S_G_AGAIN_FMT
    "%s in viaggio",  // S_G_TRAVEL_FMT
    "%s: ancora %u h",  // S_G_AT_FMT
    "%s \212 da %s",  // S_G_AWAY_FMT
    "Un giorno intero",  // S_G_STAY
    "Un pigiama party",  // S_G_NIGHT
    "Al lavoro",  // S_G_WORK
    "A casa alle %u:00",  // S_G_TODAY_FMT
    "Domani a casa, %u:00",  // S_G_TOMORROW_FMT
    "Dopodomani alle %u:00",  // S_G_LATER_FMT
    "Dalle %u:00",  // S_G_FROM_FMT
    "Invitare %s?",  // S_G_ASK_FMT
    "%s invita il tuo Pok\202mon!",  // S_G_INVITED_FMT
    "Scegli",  // S_G_PICK
    "Pi\227 tardi",  // S_G_NEXT_TIME
    "Mandare %s da %s?",  // S_G_GO_FMT
    "Scegli il nuovo compagno",  // S_G_NEW_COMP
    "Serve un amico in fattoria",  // S_G_NEED_COMP
    "Da %s arriva %s in visita!",  // S_GS_WELCOME
    "Ciao!",  // S_GS_BYE
    "Aspetto un amico per giocare",  // S_GS_WAIT
    "Sono a casa!",  // S_GS_BACK
    "Abbiamo fatto %u gol!",  // S_GS_GOALS
    "Lettini e una lucina accesa!",  // S_GS_BEDS
    "Abbiamo posato %u mattoni!",  // S_GS_BRICKS
    "Regalo di squadra: %s",  // S_COOP_GIFT_FMT
    "Niente pi\227 regali oggi",  // S_COOP_GIFT_DONE
    "Qui hai gi\205 vinto",  // S_COOP_HAD
    "VISTA",  // S_VIEW_SCENE
    "PRATO",  // S_VIEW_YARD
    "Nuovi",  // S_REL_STRANGER
    "Si conoscono",  // S_REL_KNOWN
    "Buoni amici",  // S_REL_FRIEND
    "Inseparabili",  // S_REL_CLOSE
    "POSALO QUI",  // S_NEST_PUT
    "Giorni rimasti: %u",  // S_NEST_DAYS_FMT
    "Pronto! Tocca l'uovo",  // S_NEST_READY
    "Ci sono gi\205 3 uova",  // S_NEST_FULL
    "Prima apri una regione",  // S_NEST_LOCKED
    "Hai trovato un uovo!",  // S_NEST_FOUND
    "Un giorno d'attesa in meno",  // S_NEST_POTION
    "Una al giorno per uovo",  // S_NEST_TODAY
    "Toccami",  // S_NEST_TAP
    "Nessun uovo fuori",  // S_NEST_NONE
    "Quale uovo?",  // S_NEST_WHICH
    "Lo svegliamo?",  // S_NEST_WAKE
    "Resta l'ultimo",  // S_NEST_LAST
    "Aprire quest'uovo?",  // S_NEST_OPEN
    "Nessuno",  // S_NEST_NONEW
    "3 uova per te!",  // S_NEST_GIFT
    "Nel tuo zaino",  // S_NEST_BAG
    "Uova in attesa",  // S_NEST_ROW
    "NUOVO!",  // S_HATCH_NEW
    "Comune",  // S_RAR_COMMON
    "Raro",  // S_RAR_RARE
    "Leggendario",  // S_RAR_LEGEND
    "Il piccolo va al ranch",  // S_HATCH_FARM
    "%s c'\212 gi\205",  // S_HATCH_WHY_FMT
    "Torniamo a casa?",  // S_TRIP_HOME_Q
    "Ci vuole un giorno",  // S_TRIP_DAY
    "A casa domani alle 7",  // S_TRIP_TMRW
    "A casa oggi alle 7",  // S_TRIP_TODAY
    "A CASA",  // S_TRIP_HOME
    "RESTIAMO",  // S_TRIP_STAY
    "In viaggio verso casa",  // S_TRIP_GOING
    "VIAGGIARE",  // S_TRIP_KEEP
    "Partiamo per un viaggio?",  // S_TRIP_GO_Q
    "Ogni giorno un posto nuovo",  // S_TRIP_GO_HINT
    "Mancano le mappe",  // S_TRIP_NO_MAPS
    "Mappe da aggiornare",  // S_TRIP_OLD_MAPS
    "Siamo arrivati!",  // S_TRIP_HERE
    "Di nuovo a casa!",  // S_TRIP_BACK
    "Sereno",  // S_SKY_CLEAR
    "Nuvoloso",  // S_SKY_CLOUDY
    "Nebbia",  // S_SKY_FOG
    "Pioggia",  // S_SKY_RAIN
    "Neve",  // S_SKY_SNOW
    "Temporale",  // S_SKY_STORM
    "Giorno",  // S_SKY_DAY
    "Sera",  // S_SKY_DUSK
    "Notte",  // S_SKY_NIGHT
    "Alba",  // S_SKY_DAWN
    "Nuovo timbro!",  // S_STAMP_NEW
    "Timbro gi\205 preso",  // S_STAMP_HAD
    "ATLANTE",  // S_HUB_MAPBOOK
    "Timbri %u",  // S_STAMPS_TOTAL_FMT
    "Timbri %u/%u",  // S_MAP_STAMPS_FMT
    "Non ancora aperta",  // S_MAP_LOCKED
    "Nessuna cartolina",  // S_MAP_NO_CARDS
    "tocca: cartoline",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "VISTA a uova schiuse",  // S_VIEW_EGGS
    "VISTA al ritorno a casa",  // S_VIEW_TRIP
    "Controlla la scheda SD",  // S_TRIP_CHECK_SD
    "Inserisci la SD e riavvia",  // S_TRIP_RESTART
    "Mappe di viaggio %d/%d",  // S_TRIP_PACKS
    "manca %s",  // S_TRIP_MISSING
    "aggiorna %s",  // S_TRIP_UPDATE
    "Finito",  // S_NONE
    "Pieno per oggi",  // S_FRUIT_FULL_FARM
    "VOCE",  // S_VZ_TITLE
    "Tieni e parla",  // S_VZ_HOLD
    "Lascia per finire",  // S_VZ_REC
    "Tieni pi\227 a lungo",  // S_VZ_SHORT
    "Tocca per ascoltare",  // S_VZ_TAP
    "Rifai",  // S_VZ_AGAIN
    "Invia",  // S_VZ_SEND
    "Ultimo messaggio",  // S_VZ_LAST
    "Attiva il suono",  // S_VZ_MUTE
    "Errore microfono",  // S_VZ_NOMIC
    "Voce di %s",  // S_VZ_FROM_FMT
    "Io: %s",  // S_ME_FMT
    "IL MIO NOME:",  // S_MY_NAME
    "SOPRANNOME:",  // S_NICK
    "Fatto! Gli amici lo vedranno",  // S_NAME_SAVED
    "Non salvato",  // S_NAME_FAIL
    "Tempo di gioco",  // S_PT_TITLE
    "Scegli un codice",  // S_PT_CHOOSE
    "Inserisci di nuovo",  // S_PT_AGAIN
    "Codice genitore",  // S_PT_CODE
    "Codici diversi",  // S_PT_MISMATCH
    "Codice errato",  // S_PT_WRONG
    "Aspetta un minuto",  // S_PT_WAIT
    "Scegli un altro codice",  // S_PT_OTHER
    "Gioco",  // S_PT_PLAY
    "Pausa",  // S_PT_REST
    "Pausa subito",  // S_PT_NOW
    "AVVIA",  // S_PT_START
    "FERMA",  // S_PT_STOP
    "Cambia codice",  // S_PT_CHG
    "Timer avviato",  // S_PT_STARTED
    "Timer spento",  // S_PT_STOPPED
    "Codice salvato",  // S_PT_CODE_OK
    "Ancora 5 minuti",  // S_PT_WARN5
    "Ancora 1 minuto",  // S_PT_WARN1
    "Ora di riposo",  // S_PT_REST_TITLE
    "Torna tra %u min",  // S_PT_BACK_M_FMT
    "Torna tra %uh %um",  // S_PT_BACK_HM_FMT
    "Torna tra %u h",  // S_PT_BACK_H_FMT
    "Si gioca!",  // S_PT_DONE
    "%uh %um",  // S_PT_HM_FMT
  },
  // ---------------- PT ----------------
  {
    "Evoluindo!",  // S_EVOLVING
    "Nham nham!",  // S_EATING
    "Ele gosta!",  // S_LIKES
    "Est\240 com fome!",  // S_HUNGRY
    "Precisa de banho!",  // S_NEEDS_BATH
    "Exausto...",  // S_EXHAUSTED
    "Triste...",  // S_SAD
    "Um pouco gordinho...",  // S_CHUBBY
    "\220 SHINY!!",  // S_IS_SHINY
    "Est\240 feliz",  // S_HAPPY
    "VALEU! At\202 mais na fazenda",  // S_FAREWELL
    "Fugiu...",  // S_RUNAWAY
    "Tchau! Acena",  // S_GOODBYE
    "OVO",  // S_EGG_HDR
    "Ovo lend\240rio!?",  // S_EGG_LEGEND
    "Ovo raro!",  // S_EGG_RARE
    "Toque no ovo...",  // S_EGG_TOUCH
    "Mexe-se!",  // S_EGG_MOVES
    "Quase l\240!",  // S_EGG_ALMOST
    "POK\220DEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Niv.%u",  // S_NAME_FMT
    "Soltar %s?",  // S_RELEASE_FMT
    "SIM",  // S_YES
    "NAO",  // S_NO
    "AJUSTES",  // S_SET_TIME
    "p/ cima: voltar",  // S_CLOCK_CANCEL
    "Idioma",  // S_LANG_LABEL
    "MEDALHA!",  // S_MEDAL_BANNER
    "OTIMO!",  // S_GREAT
    "%u DIAS SEGUIDOS!",  // S_STREAK_DAYS_FMT
    "SEQ %u  rec %u",  // S_STREAK_FMT
    "LA\200O",  // S_VIN
    "IDADE %lu dias",  // S_INFO_FMT
    "toque no nome: renomear",  // S_RENAME_HINT
    "HABILIDADE",  // S_BATTLE
    "FOR",  // S_STAT_ATK
    "RES",  // S_STAT_DEF
    "VEL",  // S_STAT_SPE
    "PES",  // S_STAT_WGT
    "MEDALHAS %d/%d",  // S_MEDALS_FMT
    "toque: voltar",  // S_BACK
    "NOME:",  // S_NAME
    "toque: sair",  // S_DETAIL_BACK
    "COM",  // S_BAR_FOOD
    "ALE",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "HIG",  // S_BAR_HYG
    "PROGRESSO",  // S_PROGRESS
    "Niv.%u",  // S_LVL_FMT
    "%u min para Niv.%u",  // S_NEXT_LVL_FMT
    "EVOLUCAO",  // S_EVO_LABEL
    "Forma final",  // S_FINAL_FORM
    "Pronto a evoluir!",  // S_EVO_READY
    "Tudo a 40 para evoluir",  // S_EVO_BLOCKED
    "Evolui em %ud %uh",  // S_EVO_IN_FMT
    "Descuidos: %u",  // S_MISTAKES_FMT
    "SOM ON",  // S_SND_ON
    "SOM OFF",  // S_SND_OFF
    "EVOLUIR",  // S_EVO_TAP
    "%s quer ir \205 fazenda",  // S_FAREWELL_BTN
    "%s sente-se abandonado...",  // S_RUNAWAY_BTN
    "Evoluir?",  // S_EVO_Q
    "Manter forma",  // S_EVO_KEEP
    "Ir morar na fazenda?",  // S_FAR_Q
    "Ir \205 fazenda",  // S_FAR_GO
    "Ficar juntos",  // S_FAR_STAY
    "Escolhe o inicial",  // S_CHOOSE_STARTER
    "Sem sprites",  // S_NO_SPRITES
    "Carrega-os no SD",  // S_LOAD_SPRITES
    "Est\240 doente...",  // S_SICK
    "Guardar",  // S_COLLECT
    "Soltar",  // S_RELEASE
    "FAZENDA %u",  // S_FARM_FMT
    "Fazenda vazia",  // S_FARM_EMPTY
    "Trocar",  // S_SWAP
    "Choque o ovo primeiro",  // S_HATCH_FIRST
    "Para a fazenda!",  // S_TO_FARM
    "Precisa de cartao SD",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNOVA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "LOJA  %ld",  // S_SHOP_FMT
    "BOLSA",  // S_BAG
    "DOCE",  // S_ITEM_CANDY
    "REM\220DIO",  // S_ITEM_MEDICINE
    "PO\200AO FOR",  // S_ITEM_POTION_STR
    "PO\200AO VEL",  // S_ITEM_POTION_SPD
    "AMULETO",  // S_ITEM_SHINY_CHARM
    "OVO",  // S_ITEM_EGG_COMMON
    "OVO RARO",  // S_ITEM_EGG_RARE
    "OVO LENDARIO",  // S_ITEM_EGG_LEGEND
    "Comprado!",  // S_BOUGHT
    "Faltam pontos",  // S_NO_POINTS
    "Acabou - v\240 \205 loja",  // S_NONE_LEFT
    "Pronto!",  // S_USED
    "J\240 est\240 no m\240ximo",  // S_MAXED
    "Saud\240vel!",  // S_NOT_SICK
    "Vale no pr\242ximo ovo",  // S_CHARM_AUTO
    "Sem parceiro",  // S_NO_PARTNER
    "Escolha um ovo",  // S_PICK_EGG
    "LOJA",  // S_GO_SHOP
    "%u jogos %u vit\242rias",  // S_REPORT_FMT
    "+%ld pontos",  // S_REPORT_PTS_FMT
    "Novo recorde!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Celular: rede TamaPoke",  // S_WIFI_HINT1
    "abra 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi salvo",  // S_WIFI_SAVED
    "Buscando partidas...",  // S_SYNCING
    "Erro ao buscar",  // S_SYNC_FAIL
    "Feliz Ano Novo!",  // S_HOL_NEWYEAR
    "Feliz Ano Novo Lunar!",  // S_HOL_CNY
    "Festa das Lanternas!",  // S_HOL_LANTERN
    "Feliz Dia do Amor!",  // S_HOL_VALENTINE
    "Feliz P\240scoa!",  // S_HOL_EASTER
    "Feliz Dia das Maes!",  // S_HOL_MOTHER
    "Festa do Barco-Dragao!",  // S_HOL_DRAGONBOAT
    "Feliz Dia dos Pais!",  // S_HOL_FATHER
    "Feliz Dia do Canad\240!",  // S_HOL_CANADA
    "Festival da Lua!",  // S_HOL_MIDAUTUMN
    "Feliz A\207ao de Gra\207as!",  // S_HOL_THANKSGIVING
    "Feliz Halloween!",  // S_HOL_HALLOWEEN
    "Feliz Natal!",  // S_HOL_CHRISTMAS
    "Parab\202ns, %s!",  // S_HOL_BIRTHDAY
    "DEX %s COMPLETA",  // S_REGION_DONE_FMT
    "+%d pts  Ovo shiny!",  // S_REGION_REWARD_FMT
    "LENDARIO SHINY",  // S_ITEM_EGG_REGION
    "Adora a chuva!",  // S_WX_LIKE_RAIN
    "Odeia a chuva...",  // S_WX_HATE_RAIN
    "Neve! Oba!",  // S_WX_LIKE_SNOW
    "Brr... que frio",  // S_WX_COLD
    "Que sol gostoso!",  // S_WX_LIKE_SUN
    "PASSOS HOJE %lu",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Sem lembran\207as",  // S_ALBUM_EMPTY
    "Foi morar na fazenda",  // S_END_FAREWELL
    "Fugiu",  // S_END_RUNAWAY
    "Foi solto",  // S_END_RELEASE
    "Foi \205 fazenda",  // S_END_FARM
    "Tranquilo",  // S_NAT_EASY
    "Guloso",  // S_NAT_GLUTTON
    "Brincalhao",  // S_NAT_PLAYFUL
    "Limpo",  // S_NAT_TIDY
    "Molenga",  // S_NAT_LAZY
    "Bom dia!",  // S_SAY_MORNING
    "Que soninho...",  // S_SAY_NIGHT
    "Quero uma fruta...",  // S_SAY_HUNGRY
    "Banho agora?",  // S_SAY_DIRTY
    "Brinca comigo!",  // S_SAY_BORED
    "Que cansa\207o...",  // S_SAY_TIRED
    "Voc\210 ganhou %u jogos!",  // S_SAY_CHESS_WIN_FMT
    "Bons jogos ontem!",  // S_SAY_CHESS_PLAYED
    "Te amo, %s!",  // S_SAY_LOVE
    "Oi!",  // S_SAY_HI
    "Minha barriga ronca",  // S_SAY_GLUTTON
    "Vamos brincar!",  // S_SAY_PLAYFUL
    "Gosto de ficar limpo",  // S_SAY_TIDY
    "S\242 mais 5 minutinhos",  // S_SAY_LAZY
    "Que dia bonito",  // S_SAY_EASY
    "La\207o",  // S_ACC_BOW
    "Flor",  // S_ACC_FLOWER
    "Bon\202",  // S_ACC_CAP
    "Chap\202u bruxa",  // S_ACC_WITCH
    "Cartola",  // S_ACC_TOPHAT
    "Coroa",  // S_ACC_CROWN
    "ACESSORIOS",  // S_ACCESSORIES
    "JA TEM",  // S_OWNED
    "USANDO",  // S_WEARING
    "Colocou!",  // S_PUT_ON
    "Tirou",  // S_TAKE_OFF
    "%s veio visitar!",  // S_VISIT_FMT
    "Sem backup ainda",  // S_NO_BACKUP
    "Restaurar este backup?",  // S_RESTORE_Q
    "Restaurando...",  // S_RESTORING
    "Que bom~",  // S_SAY_STROKE
    "COLHEITA!",  // S_HARVEST
    "+%u pts",  // S_HARVEST_PTS_FMT
    "Hehe~",  // S_SAY_HEAD
    "Hihihi!",  // S_SAY_BELLY
    "Haha, que c\242cegas!",  // S_SAY_TICKLE
    "Ei, para!",  // S_SAY_ANNOYED
    "Uhuuu!",  // S_SAY_SPIN
    "Del\241cia!",  // S_SAY_YUM
    "Que legal!",  // S_SAY_FUN
    "*espregui\207a*",  // S_SAY_STRETCH
    "Tomei meu rem\202dio!",  // S_SAY_SELFMED
    "PO\200AO OVO",  // S_ITEM_POTION_HATCH
    "Nao precisa agora",  // S_CANT_USE
    "BLOQUEADA",  // S_REGION_LOCKED
    "Registre todos os Pok\202mon de ovo de",  // S_UNLOCK_HINT
    "NOVA REGIAO!",  // S_REGION_UNLOCK
    "fica cansado %u%% menos",  // S_FX_STA_FMT
    "fica triste %u%% menos",  // S_FX_VIT_FMT
    "adoece %u%% menos",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "DOM",  // S_WD_0
    "SEG",  // S_WD_1
    "TER",  // S_WD_2
    "QUA",  // S_WD_3
    "QUI",  // S_WD_4
    "SEX",  // S_WD_5
    "SAB",  // S_WD_6
    "NUMEROS",  // S_STATS
    "Criados",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regioes abertas",  // S_ST_UNLOCKED
    "Regioes feitas",  // S_ST_DONE
    "Melhor seq.",  // S_ST_STREAK
    "Medalhas",  // S_ST_MEDALS
    "Passos",  // S_ST_STEPS
    "Pontos xadrez",  // S_ST_CHESS
    "Fazenda",  // S_ST_FARM
    "toque: abrir",  // S_TAP_OPEN
    "ATUALIZAR",  // S_SYNC_NOW
    "Sem jogos novos",  // S_SYNC_NONE
    "e seu nome no chess.com",  // S_WIFI_HINT3
    "Ponha o nome chess.com no WI-FI",  // S_NEED_CHESS
    "10.000 passos! +10 pts",  // S_SAY_STEP_BONUS
    "ATIVIDADES",  // S_HUB_TITLE
    "TORNEIO",  // S_HUB_SPORTS
    "Ganhe uma Megapedra",  // S_HUB_SPORTS_HINT
    "Dormindo...",  // S_ASLEEP
    "p/ direita: voltar",  // S_SWIPE_R_BACK
    "MEGAPEDRA",  // S_ITEM_MEGA_STONE
    "MEGA %s%s",  // S_MEGA_NAME_FMT
    "Sem forma Mega",  // S_MEGA_NO_FORM
    "J\240 \202 Mega",  // S_MEGA_ALREADY
    "MEGAEVOLUIU!",  // S_SAY_MEGA
    "Voltou ao normal",  // S_SAY_MEGA_END
    "100m RASOS",  // S_EV_SPRINT
    "BARREIRAS",  // S_EV_HURDLES
    "50m NADO",  // S_EV_SWIM
    "SALTO LONGO",  // S_EV_LONGJUMP
    "SALTO ALTURA",  // S_EV_HIGHJUMP
    "Pura velocidade",  // S_HOW_SPRINT
    "Velocidade e pulo",  // S_HOW_HURDLES
    "Velocidade e f\223lego",  // S_HOW_SWIM
    "For\207a e velocidade",  // S_HOW_LONGJUMP
    "Pura for\207a",  // S_HOW_HIGHJUMP
    "toque: jogar",  // S_TAP_START
    "VAI!",  // S_GO
    "OURO!",  // S_GOLD
    "PRATA",  // S_SILVER
    "BRONZE",  // S_BRONZE
    "Ganhou uma Megapedra!",  // S_GOT_STONE
    "J\240 ganhou a pedra hoje",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "vs %s e %s",  // S_VS_FMT
    "Est\240 cansado",  // S_TOO_TIRED
    "VOCE",  // S_YOU
    "B\223nus: El\202trico, Lutador",  // S_BONUS_SPRINT
    "B\223nus: Lutador, Inseto",  // S_BONUS_HURDLES
    "B\223nus: Agua, Gelo",  // S_BONUS_SWIM
    "B\223nus: Lutador, Voador",  // S_BONUS_LONGJUMP
    "B\223nus: Voador, Ps\241quico",  // S_BONUS_HIGHJUMP
    "Voc\210 +%u%%",  // S_BONUS_UP_FMT
    "Voc\210 -%u%%",  // S_BONUS_DOWN_FMT
    "Na grama: ",  // S_GRASS_FOUND
    "C\242d. passos celular",  // S_ST_PHONE
    "PESOS",  // S_EV_LIFT
    "ESCALADA",  // S_EV_CLIMB
    "MERGULHO",  // S_EV_DIVE
    "PATINA\200AO",  // S_EV_SKATE
    "TOCHA",  // S_EV_TORCH
    "TRILHA",  // S_EV_TRAIL
    "Pura for\207a",  // S_HOW_LIFT
    "For\207a e velocidade",  // S_HOW_CLIMB
    "Pura t\202cnica",  // S_HOW_DIVE
    "Pura velocidade",  // S_HOW_SKATE
    "Puro f\223lego",  // S_HOW_TORCH
    "Um pouco de tudo",  // S_HOW_TRAIL
    "B\223nus: Lutador, Met\240lico, Pedra",  // S_BONUS_LIFT
    "B\223nus Pedra, Terrestre, Inseto",  // S_BONUS_CLIMB
    "B\223nus: Agua, Ps\241quico, Voador",  // S_BONUS_DIVE
    "B\223nus: Gelo, Fada",  // S_BONUS_SKATE
    "B\223nus: Fogo, Dragao",  // S_BONUS_TORCH
    "B\223nus: Sombrio, Fantasma, Veneno",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pts",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "GINASIO",  // S_GYMS
    "GINASIO %s",  // S_GYMS_TITLE_FMT
    "Ins\241gnias %u/8",  // S_BADGES_FMT
    "LIGA",  // S_LEAGUE
    "CAMPEAO",  // S_CHAMPION
    "deslize: regioes",  // S_GYMS_HINT
    "Ganhe as 8 ins\241gnias antes",  // S_LEAGUE_LOCKED
    "J\240 tentou hoje",  // S_GYM_TRIED
    "Ganhe a ins\241gnia anterior",  // S_GYM_NEED_BADGE
    "Tenha 2 na fazenda",  // S_NEED_FARM2
    "Elite dos 4",  // S_ELITE
    "Campeao",  // S_CHAMP_ROLE
    "DESAFIAR",  // S_CHALLENGE
    "REVANCHE",  // S_REMATCH
    "ESCOLHA 2",  // S_PICK_TWO
    "AVAN\200AR",  // S_NEXT
    "EQUIPE",  // S_LINEUP
    "Toque no seu e troque",  // S_LINEUP_HINT
    "COME\200AR",  // S_START
    "%s  Rodada %u/3",  // S_ROUND_FMT
    "Ganhou!",  // S_ROUND_WON
    "Perdeu",  // S_ROUND_LOST
    "toque: continuar",  // S_TAP_NEXT
    "Ganhou %s!",  // S_GOT_BADGE_FMT
    "E mais: %s",  // S_ALSO_GOT_FMT
    "Perdeu. Tente de novo amanha",  // S_GYM_LOST
    "CAMPEAO!",  // S_LEAGUE_WON
    "Fim da Liga. Tente amanha",  // S_LEAGUE_LOST
    "Normal",  // S_TY_NORMAL
    "Fogo",  // S_TY_FIRE
    "Agua",  // S_TY_WATER
    "Planta",  // S_TY_GRASS
    "El\202trico",  // S_TY_ELECTRIC
    "Gelo",  // S_TY_ICE
    "Lutador",  // S_TY_FIGHTING
    "Venenoso",  // S_TY_POISON
    "Terrestre",  // S_TY_GROUND
    "Voador",  // S_TY_FLYING
    "Ps\241quico",  // S_TY_PSYCHIC
    "Inseto",  // S_TY_BUG
    "Pedra",  // S_TY_ROCK
    "Fantasma",  // S_TY_GHOST
    "Dragao",  // S_TY_DRAGON
    "Sombrio",  // S_TY_DARK
    "Met\240lico",  // S_TY_STEEL
    "Fada",  // S_TY_FAIRY
    "%u ins\241gnias",  // S_BADGES_TOTAL_FMT
    "LAZER",  // S_HUB_FUN
    "Pesca, pomar, mina...",  // S_HUB_FUN_HINT
    "LAZER  %ld",  // S_FUN_TITLE_FMT
    "POMAR",  // S_FUN_GARDEN
    "PESCA",  // S_FUN_FISH
    "MINA",  // S_FUN_MINE
    "TESOURO",  // S_FUN_QUEST
    "Planta Inseto Terrestre Veneno Fada",  // S_NEED_GARDEN
    "Precisa: Agua Gelo Dragao",  // S_NEED_FISH
    "Precisa: Pedra Met\240lico Lutador Fogo",  // S_NEED_MINE
    "Normal Voador El\202t Ps\241q Fant Sombrio",  // S_NEED_QUEST
    "Podem ir: %u",  // S_FUN_WHO_FMT
    "%u pts",  // S_PTS_COST_FMT
    "Xadrez: sorte dupla!",  // S_LUCK_WON
    "Jogou xadrez: +1 pr\210mio",  // S_LUCK_PLAYED
    "Jogue xadrez e tenha sorte",  // S_LUCK_NONE
    "QUEM VAI?",  // S_WHO_GOES
    "Ca\207ando tesouros",  // S_AWAY
    "Faltam %u min",  // S_MIN_LEFT_FMT
    "Faltam %u h",  // S_HOURS_LEFT_FMT
    "%u maduras",  // S_RIPE_FMT
    "Voltou! Pegue",  // S_QUEST_BACK
    "PLANTAR",  // S_PLANT
    "REGAR",  // S_WATER
    "COLHEITA",  // S_REAP
    "J\240 regado",  // S_WATERED
    "Madura!",  // S_RIPE
    "Rel\242gio sem hora",  // S_TIME_UNSET
    "LAN\200AR",  // S_CAST
    "Espere o peixe...",  // S_WAIT_BITE
    "J\240! Toque!",  // S_BITE
    "Que peixao!",  // S_GREAT_CATCH
    "S\242 um peixinho",  // S_SMALL_CATCH
    "CAVAR",  // S_DIG
    "Toque na pedra!",  // S_TAP_ROCK
    "PARTIR",  // S_GO_OUT
    "Volta em 1 hora",  // S_BACK_IN_HOUR
    "PEGAR",  // S_CLAIM
    "Algu\202m j\240 saiu",  // S_QUEST_BUSY
    "Ganhou",  // S_LOOT
    "FRUTA FOR",  // S_ITEM_FRUIT_STA
    "FRUTA RES",  // S_ITEM_FRUIT_RES
    "FRUTA VEL",  // S_ITEM_FRUIT_VIT
    "FRUTA OURO",  // S_ITEM_FRUIT_GOLD
    "PEIXE",  // S_ITEM_FISH
    "P\220ROLA",  // S_ITEM_PEARL
    "MEGAFRAGMENTO",  // S_ITEM_SHARD
    "OVO DE AGUA",  // S_ITEM_EGG_WATER
    "OVO FOSSIL",  // S_ITEM_EGG_FOSSIL
    "Cheio hoje: s\242 um lanche",  // S_FRUIT_FULL
    "10 fragmentos = 1 Megapedra",  // S_SHARD_AUTO
    "FOR +3",  // S_FRUIT_STA_UP
    "RES +3",  // S_FRUIT_RES_UP
    "VEL +3",  // S_FRUIT_VIT_UP
    "Tudo +3, que alegria!",  // S_FRUIT_GOLD_UP
    "Que alegria!",  // S_PEARL_HAPPY
    "Nham, cheinho!",  // S_FISH_YUM
    "FAZENDA",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "RESTAURAR",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Bom em: %s, %s",  // S_GOOD_AT_FMT
    "PS %u  ATQ %u  DEF %u  VEL %u",  // S_BASE_FMT
    "FOR %u  RES %u  VEL %u",  // S_TRAIN_FMT
    "Tente outra equipe,",  // S_GYM_TIP1
    "ou treine com frutas",  // S_GYM_TIP2
    "Ins\241gnias",  // S_ST_BADGES
    "T\241tulos da Liga",  // S_ST_CHAMP
    "Achados",  // S_ST_FUN
    "%u h",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Comprar: %u pts?",  // S_BUY_FOR_FMT
    "Gastar %u pts?",  // S_SPEND_Q_FMT
    "PONTOS  %ld",  // S_BOOK_FMT
    "Esta semana",  // S_THIS_WEEK
    "Xadrez +%u (ganhou %u)",  // S_BOOK_CHESS_FMT
    "Passos +%u  Outros +%u",  // S_BOOK_IN_FMT
    "Loja -%u  Lazer -%u",  // S_BOOK_OUT_FMT
    "Sem. passada: +%u  -%u",  // S_BOOK_LAST_FMT
    "Quase tudo veio do xadrez!",  // S_BOOK_CHESS_TOP
    "Jogue xadrez p/ ganhar mais",  // S_BOOK_MORE_CHESS
    "SEM. PASSADA",  // S_WEEK_BANNER
    "Xadrez +%u, gastou %u",  // S_WEEK_SUM_FMT
    "HOQUEI",  // S_HOCKEY_BANNER
    "%u min hoje, +%u pts",  // S_HOCKEY_FMT
    "%u min hoje (j\240 no m\240ximo)",  // S_HOCKEY_MAX_FMT
    "AMIGOS",  // S_HUB_LINK
    "Junte os aparelhos",  // S_HUB_LINK_HINT
    "Procurando amigos...",  // S_LINK_WAITING
    "Ningu\202m aqui ainda",  // S_LINK_NOBODY
    "Toque: ser amigos",  // S_LINK_TAP
    "Amigo, conectado",  // S_LINK_FRIEND_OK
    "Amigo",  // S_LINK_FRIEND
    "Reconectar",  // S_LINK_REPAIR
    "Est\240 longe",  // S_LINK_FAR
    "Desatualizado",  // S_LINK_UPDATE
    "Treinador de %s",  // S_LINK_ASK_FMT
    "Ser amigos?",  // S_LINK_ASK2
    "quer ser seu amigo",  // S_LINK_ASKED2
    "Esperando o SIM...",  // S_LINK_WAIT_YES
    "Igual nas duas telas?",  // S_LINK_CODE_HINT
    "Agora \202 amigo de %s!",  // S_LINK_DONE_FMT
    "Falhou, tente de novo",  // S_LINK_FAIL
    "Disse nao",  // S_LINK_SAID_NO
    "Reconectar?",  // S_LINK_REPAIR_Q
    "Lista de amigos cheia",  // S_LINK_FULL
    "BRINCAR",  // S_FR_PLAY
    "Pular juntos",  // S_FR_PLAY_SUB
    "MIMO",  // S_FR_GIFT
    "Da sua bolsa",  // S_FR_GIFT_SUB
    "CORRIDA",  // S_FR_RACE
    "Provas do torneio",  // S_FR_RACE_SUB
    "LIDER",  // S_FR_GYM
    "Voc\210 2 + amigo 1",  // S_FR_GYM_SUB
    "FOTOS",  // S_FR_PHOTO
    "%u at\202 agora",  // S_FR_PHOTO_SUB_FMT
    "Amigo precisa atualizar",  // S_FR_OLD
    "Toquem juntos no Pok\202mon!",  // S_FR_HIFIVE_HINT
    "Toca aqui!",  // S_FR_HIFIVE
    "Qual presente?",  // S_FR_GIFT_PICK
    "Sua bolsa est\240 vazia",  // S_FR_GIFT_EMPTY
    "Dar de presente?",  // S_FR_GIFT_Q
    "Esperando o amigo...",  // S_FR_GIFT_WAIT
    "%s te mandou",  // S_FR_GIFT_IN_FMT
    "%s. Aceita?",  // S_FR_GIFT_IN2_FMT
    "Presente entregue!",  // S_FR_GIFT_SENT
    "Recusado: voltou \205 bolsa",  // S_FR_GIFT_BACK
    "Ganhou %s!",  // S_FR_GIFT_GOT_FMT
    "%s quer correr",  // S_FR_RACE_IN_FMT
    "%s quer gin\240sio",  // S_FR_GYM_IN_FMT
    "%s - vamos?",  // S_FR_GO_Q_FMT
    "Esperando seu amigo...",  // S_FR_WAIT_FRIEND
    "Seu amigo est\240 ocupado",  // S_FR_BUSY
    "Pok\202mon do amigo nao pode ir",  // S_FR_CANT
    "Seu amigo saiu",  // S_FR_GONE
    "Escolha 1 da fazenda",  // S_PICK_ONE
    "Venceram juntos!",  // S_FR_WON
    "Nao deu desta vez",  // S_FR_LOST
    "Sem fotos ainda",  // S_FR_NO_PHOTOS
    "Corram!",  // S_FR_RUN
    "Pega!",  // S_FR_CATCH
    "Dancem!",  // S_FR_DANCE
    "JUNTOS",  // S_LINK_TITLE
    "Juntos e cartas",  // S_HUB_FRIENDS_SUB
    "Visita, carta, mimo",  // S_ML_READY
    "Encontrem-se 1 vez",  // S_ML_NEED_MEET
    "Sem amigos ainda",  // S_ML_NO_FRIENDS
    "ATUALIZAR",  // S_ML_SYNC
    "Envio em breve",  // S_ML_SYNCING
    "VISITAR",  // S_ML_VISIT
    "Mande seu parceiro",  // S_ML_VISIT_SUB
    "CARTA",  // S_ML_CARD
    "Um mensageiro leva",  // S_ML_CARD_SUB
    "MIMO",  // S_ML_GIFT
    "%u a caminho",  // S_ML_ONWAY_FMT
    "Qual mensageiro?",  // S_ML_PICK_MSGR
    "O que dizer?",  // S_ML_PICK_PHRASE
    "Qual figurinha?",  // S_ML_PICK_STICKER
    "%s vai levar",  // S_ML_CARRIES_FMT
    "Enviar?",  // S_ML_SEND_Q
    "Visitar %s?",  // S_ML_VISIT_Q_FMT
    "Enviado! Chega na pr\242xima conexao",  // S_ML_SENT
    "Muitas cartas, espere um pouco",  // S_ML_FULL
    "Chega de visitas hoje",  // S_ML_LIMIT
    "De %s:",  // S_ML_FROM_CARD_FMT
    "%s te mandou:",  // S_ML_FROM_GIFT_FMT
    "De %s, %s veio te ver!",  // S_ML_VISITED_FMT
    "Um presente voltou \205 bolsa",  // S_ML_BACK
    "Toque p/ abrir",  // S_ML_TAP
    "Ol\240!",  // S_PH_HELLO
    "Saudades!",  // S_PH_MISS
    "Vamos brincar!",  // S_PH_PLAY
    "At\202 amanha!",  // S_PH_TOMORROW
    "Bom dia!",  // S_PH_MORNING
    "Bons sonhos!",  // S_PH_DREAMS
    "Obrigado!",  // S_PH_THANKS
    "Voc\210 consegue!",  // S_PH_CHEER
    "Feliz anivers\240rio!",  // S_PH_BIRTHDAY
    "Tive um dia \242timo!",  // S_PH_HAPPY
    "Ganhei no xadrez hoje!",  // S_PH_CHESS
    "Meu Pok\202mon evoluiu!",  // S_PH_EVOLVED
    "BACKUP",  // S_BACKUP
    "SALVAR JA",  // S_BK_SAVE
    "Salvar novo backup?",  // S_BK_SAVE_Q
    "Backup salvo",  // S_BK_SAVED
    "Backup falhou",  // S_BK_FAIL
    "PREMIO",  // S_REWARD_BANNER
    "+%u pts (%u hoje)",  // S_REWARD_FMT
    "H\242quei +%u  Pr\210mio +%u",  // S_BOOK_EXTRA_FMT
    "Nao evolui dormindo",  // S_EVO_ASLEEP
    "A pr\242xima forma est\240 na fazenda",  // S_EVO_FARM
    "Cidade salva",  // S_PLACE_OK
    "Cidade nao achada",  // S_PLACE_BAD
    "PO\200AO RES",  // S_ITEM_POTION_END
    "ALTO",  // S_VOL_HIGH
    "M\220DIO",  // S_VOL_MED
    "BAIXO",  // S_VOL_LOW
    "%uh %umin para Niv.%u",  // S_NEXT_LVL_H_FMT
    "Ajuste o WI-FI antes",  // S_ML_NO_WIFI
    "Registre 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
    "MENTA",  // S_ITEM_MINT
    "J\240 tem um na fazenda",  // S_FARM_HAS_ONE
    "TROCAR",  // S_FR_TRADE
    "Pok\202mon da fazenda",  // S_FR_TRADE_SUB
    "%s quer trocar:",  // S_FR_TRADE_IN_FMT
    "Trocar!",  // S_FR_TRADE_GO
    "Voc\210 ganhou %s!",  // S_FR_TRADE_GOT_FMT
    "Sem troca desta vez",  // S_FR_TRADE_NO
    "%s j\240 tem esse",  // S_FR_TRADE_HAS_FMT
    "Escolha outro",  // S_FR_TRADE_SAME
    "DOCE BRILHANTE",  // S_ITEM_SHINY_CANDY
    "%s agora \202 brilhante!",  // S_SHINY_NOW_FMT
    "Sem cores brilhantes",  // S_NO_SHINY_ART
    "Convidar",  // S_G_INVITE
    "Pode convidar",  // S_G_READY
    "%s: at\202 %u:00",  // S_G_WAIT_FMT
    "Espero %s",  // S_G_LATE_FMT
    "%s de visita",  // S_G_STAYING_FMT
    "%s vem outro dia",  // S_G_DECLINED_FMT
    "De novo em %u h",  // S_G_AGAIN_FMT
    "%s a caminho",  // S_G_TRAVEL_FMT
    "%s: faltam %u h",  // S_G_AT_FMT
    "%s est\240 com %s",  // S_G_AWAY_FMT
    "Um dia inteiro",  // S_G_STAY
    "Uma noite fora",  // S_G_NIGHT
    "Dia de trabalho",  // S_G_WORK
    "Volta hoje \205s %u:00",  // S_G_TODAY_FMT
    "Volta amanha %u:00",  // S_G_TOMORROW_FMT
    "Volta em dois dias \205s %u:00",  // S_G_LATER_FMT
    "A partir das %u:00",  // S_G_FROM_FMT
    "Convidar %s?",  // S_G_ASK_FMT
    "%s convida seu Pok\202mon!",  // S_G_INVITED_FMT
    "Escolher",  // S_G_PICK
    "Outro dia",  // S_G_NEXT_TIME
    "Mandar %s para %s?",  // S_G_GO_FMT
    "Escolha outro parceiro",  // S_G_NEW_COMP
    "Precisa de um na fazenda",  // S_G_NEED_COMP
    "De %s chegou %s para ficar!",  // S_GS_WELCOME
    "Tchau!",  // S_GS_BYE
    "Espero um amigo para brincar",  // S_GS_WAIT
    "Voltei!",  // S_GS_BACK
    "Fizemos %u gols!",  // S_GS_GOALS
    "Dormimos em caminhas com luz.",  // S_GS_BEDS
    "Colocamos %u tijolos!",  // S_GS_BRICKS
    "Presente da equipe: %s",  // S_COOP_GIFT_FMT
    "Sem mais presentes hoje",  // S_COOP_GIFT_DONE
    "Voc\210 j\240 venceu aqui",  // S_COOP_HAD
    "VISTA",  // S_VIEW_SCENE
    "PATIO",  // S_VIEW_YARD
    "Novos",  // S_REL_STRANGER
    "Conhecidos",  // S_REL_KNOWN
    "Bons amigos",  // S_REL_FRIEND
    "Insepar\240veis",  // S_REL_CLOSE
    "COLOCAR AQUI",  // S_NEST_PUT
    "Dias que faltam: %u",  // S_NEST_DAYS_FMT
    "Pronto! Toque no ovo",  // S_NEST_READY
    "J\240 h\240 3 ovos aqui",  // S_NEST_FULL
    "Abra antes outra regiao",  // S_NEST_LOCKED
    "Voc\210 achou um ovo!",  // S_NEST_FOUND
    "Um dia a menos de espera",  // S_NEST_POTION
    "Uma por dia em cada ovo",  // S_NEST_TODAY
    "Toque aqui",  // S_NEST_TAP
    "Nenhum ovo aqui",  // S_NEST_NONE
    "Qual ovo?",  // S_NEST_WHICH
    "Vamos acordar?",  // S_NEST_WAKE
    "O \243ltimo fica",  // S_NEST_LAST
    "Abrir este ovo?",  // S_NEST_OPEN
    "Nada novo",  // S_NEST_NONEW
    "3 ovos para voc\210!",  // S_NEST_GIFT
    "Na sua bolsa",  // S_NEST_BAG
    "Ovos \205 espera",  // S_NEST_ROW
    "NOVO!",  // S_HATCH_NEW
    "Comum",  // S_RAR_COMMON
    "Raro",  // S_RAR_RARE
    "Lend\240rio",  // S_RAR_LEGEND
    "O beb\210 vai \205 fazenda",  // S_HATCH_FARM
    "J\240 tem %s l\240",  // S_HATCH_WHY_FMT
    "Voltar para casa?",  // S_TRIP_HOME_Q
    "Leva um dia inteiro",  // S_TRIP_DAY
    "Em casa amanha \205s 7",  // S_TRIP_TMRW
    "Em casa hoje \205s 7",  // S_TRIP_TODAY
    "VOLTAR",  // S_TRIP_HOME
    "FICAR",  // S_TRIP_STAY
    "A caminho de casa",  // S_TRIP_GOING
    "VIAJAR MAIS",  // S_TRIP_KEEP
    "Vamos viajar?",  // S_TRIP_GO_Q
    "Um lugar novo por dia",  // S_TRIP_GO_HINT
    "Faltam os mapas",  // S_TRIP_NO_MAPS
    "Os mapas sao antigos",  // S_TRIP_OLD_MAPS
    "Chegamos!",  // S_TRIP_HERE
    "De volta em casa!",  // S_TRIP_BACK
    "C\202u limpo",  // S_SKY_CLEAR
    "Nublado",  // S_SKY_CLOUDY
    "Neblina",  // S_SKY_FOG
    "Chuva",  // S_SKY_RAIN
    "Neve",  // S_SKY_SNOW
    "Trovoada",  // S_SKY_STORM
    "Dia",  // S_SKY_DAY
    "Anoitecer",  // S_SKY_DUSK
    "Noite",  // S_SKY_NIGHT
    "Amanhecer",  // S_SKY_DAWN
    "Carimbo novo!",  // S_STAMP_NEW
    "J\240 tem este carimbo",  // S_STAMP_HAD
    "MAPA",  // S_HUB_MAPBOOK
    "Carimbos %u",  // S_STAMPS_TOTAL_FMT
    "Carimbos %u/%u",  // S_MAP_STAMPS_FMT
    "Ainda fechada",  // S_MAP_LOCKED
    "Sem postais ainda",  // S_MAP_NO_CARDS
    "toque: postais",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "VISTA quando o ovo chocar",  // S_VIEW_EGGS
    "VISTA ao voltar para casa",  // S_VIEW_TRIP
    "Verifica o cartao SD",  // S_TRIP_CHECK_SD
    "Coloca o SD e reinicia",  // S_TRIP_RESTART
    "Mapas de viagem %d/%d",  // S_TRIP_PACKS
    "falta %s",  // S_TRIP_MISSING
    "atualizar %s",  // S_TRIP_UPDATE
    "Acabou",  // S_NONE
    "Cheio hoje",  // S_FRUIT_FULL_FARM
    "VOZ",  // S_VZ_TITLE
    "Segure e fale",  // S_VZ_HOLD
    "Solte para acabar",  // S_VZ_REC
    "Segure mais tempo",  // S_VZ_SHORT
    "Toque para ouvir",  // S_VZ_TAP
    "Refazer",  // S_VZ_AGAIN
    "Enviar",  // S_VZ_SEND
    "Voz anterior",  // S_VZ_LAST
    "Ligue o som",  // S_VZ_MUTE
    "Falha no microfone",  // S_VZ_NOMIC
    "Voz de %s",  // S_VZ_FROM_FMT
    "Eu: %s",  // S_ME_FMT
    "MEU NOME:",  // S_MY_NAME
    "APELIDO:",  // S_NICK
    "Salvo! Amigos veem",  // S_NAME_SAVED
    "Falha ao salvar",  // S_NAME_FAIL
    "Tempo de jogo",  // S_PT_TITLE
    "Escolha um c\242digo",  // S_PT_CHOOSE
    "Digite outra vez",  // S_PT_AGAIN
    "C\242digo dos pais",  // S_PT_CODE
    "C\242digos diferentes",  // S_PT_MISMATCH
    "C\242digo errado",  // S_PT_WRONG
    "Espere um minuto",  // S_PT_WAIT
    "Escolha outro c\242digo",  // S_PT_OTHER
    "Jogar",  // S_PT_PLAY
    "Pausa",  // S_PT_REST
    "Pausa j\240",  // S_PT_NOW
    "INICIAR",  // S_PT_START
    "PARAR",  // S_PT_STOP
    "Trocar c\242digo",  // S_PT_CHG
    "Tempo iniciado",  // S_PT_STARTED
    "Tempo parado",  // S_PT_STOPPED
    "C\242digo salvo",  // S_PT_CODE_OK
    "Mais 5 minutos",  // S_PT_WARN5
    "Mais 1 minuto",  // S_PT_WARN1
    "Hora de descansar",  // S_PT_REST_TITLE
    "Volta em %u min",  // S_PT_BACK_M_FMT
    "Volta em %uh %um",  // S_PT_BACK_HM_FMT
    "Volta em %u h",  // S_PT_BACK_H_FMT
    "Hora de jogar!",  // S_PT_DONE
    "%uh %um",  // S_PT_HM_FMT
  },
  // ---------------- JA ----------------
  {
    "しんかした！",  // S_EVOLVING
    "おいしい！",  // S_EATING
    "うれしそう！",  // S_LIKES
    "おなかすいた！",  // S_HUNGRY
    "おふろにいれて！",  // S_NEEDS_BATH
    "つかれた...",  // S_EXHAUSTED
    "かなしい...",  // S_SAD
    "ちょっとふとった...",  // S_CHUBBY
    "いろちがい！！",  // S_IS_SHINY
    "ごきげん！",  // S_HAPPY
    "ありがとう！まきばでまたね",  // S_FAREWELL
    "にげちゃった...",  // S_RUNAWAY
    "バイバイ！",  // S_GOODBYE
    "たまご",  // S_EGG_HDR
    "でんせつのたまご！？",  // S_EGG_LEGEND
    "めずらしいたまご！",  // S_EGG_RARE
    "たまごをタッチ...",  // S_EGG_TOUCH
    "うごいた！",  // S_EGG_MOVES
    "もうすぐ！",  // S_EGG_ALMOST
    "ずかん %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s とおわかれ？",  // S_RELEASE_FMT
    "はい",  // S_YES
    "いいえ",  // S_NO
    "せってい",  // S_SET_TIME
    "うえへ: もどる",  // S_CLOCK_CANCEL
    "ことば",  // S_LANG_LABEL
    "メダル！",  // S_MEDAL_BANNER
    "すごい！",  // S_GREAT
    "%u にちれんぞく！",  // S_STREAK_DAYS_FMT
    "れんぞく %u  きろく %u",  // S_STREAK_FMT
    "なかよし",  // S_VIN
    "うまれて%luにち",  // S_INFO_FMT
    "なまえをタッチ: へんこう",  // S_RENAME_HINT
    "のうりょく",  // S_BATTLE
    "ちから",  // S_STAT_ATK
    "ねばり",  // S_STAT_DEF
    "すばやさ",  // S_STAT_SPE
    "たいじゅう",  // S_STAT_WGT
    "メダル %d/%d",  // S_MEDALS_FMT
    "タッチ: もどる",  // S_BACK
    "なまえ:",  // S_NAME
    "おす: もどる",  // S_DETAIL_BACK
    "ごはん",  // S_BAR_FOOD
    "ごきげん",  // S_BAR_JOY
    "げんき",  // S_BAR_ENE
    "きれい",  // S_BAR_HYG
    "せいちょう",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "あと%uふんで Lv.%u",  // S_NEXT_LVL_FMT
    "しんか",  // S_EVO_LABEL
    "さいしゅうけい",  // S_FINAL_FORM
    "しんかできる！",  // S_EVO_READY
    "ぜんぶ40でしんか",  // S_EVO_BLOCKED
    "しんか: %uにち%uじかん",  // S_EVO_IN_FMT
    "おせわミス: %u",  // S_MISTAKES_FMT
    "おと",  // S_SND_ON
    "おと",  // S_SND_OFF
    "しんか",  // S_EVO_TAP
    "%sが まきばへいきたい",  // S_FAREWELL_BTN
    "%sがさびしがっている...",  // S_RUNAWAY_BTN
    "しんかする？",  // S_EVO_Q
    "このまま",  // S_EVO_KEEP
    "まきばへ いく？",  // S_FAR_Q
    "まきばへ",  // S_FAR_GO
    "いっしょにいる",  // S_FAR_STAY
    "さいしょのポケモンをえらぶ",  // S_CHOOSE_STARTER
    "スプライトなし",  // S_NO_SPRITES
    "SDにいれてください",  // S_LOAD_SPRITES
    "ぐあいがわるい...",  // S_SICK
    "あずける",  // S_COLLECT
    "おわかれ",  // S_RELEASE
    "まきば %u",  // S_FARM_FMT
    "まきばはからっぽ",  // S_FARM_EMPTY
    "いれかえ",  // S_SWAP
    "まず たまごを かえそう",  // S_HATCH_FIRST
    "まきばへ いくよ！",  // S_TO_FARM
    "SDカードが ひつよう",  // S_NEED_SD
    "カントー",  // S_REGION_1
    "ジョウト",  // S_REGION_2
    "ホウエン",  // S_REGION_3
    "シンオウ",  // S_REGION_4
    "イッシュ",  // S_REGION_5
    "カロス",  // S_REGION_6
    "アローラ",  // S_REGION_7
    "ガラル",  // S_REGION_8
    "パルデア",  // S_REGION_9
    "おみせ  %ld",  // S_SHOP_FMT
    "バッグ",  // S_BAG
    "アメ",  // S_ITEM_CANDY
    "くすり",  // S_ITEM_MEDICINE
    "ちからアップ",  // S_ITEM_POTION_STR
    "はやさアップ",  // S_ITEM_POTION_SPD
    "おまもり",  // S_ITEM_SHINY_CHARM
    "たまご",  // S_ITEM_EGG_COMMON
    "レアたまご",  // S_ITEM_EGG_RARE
    "でんせつ",  // S_ITEM_EGG_LEGEND
    "かった！",  // S_BOUGHT
    "ポイントがたりない",  // S_NO_POINTS
    "もうない おみせへ",  // S_NONE_LEFT
    "できた！",  // S_USED
    "もう MAXだよ",  // S_MAXED
    "げんきだよ",  // S_NOT_SICK
    "つぎのたまごにきくよ",  // S_CHARM_AUTO
    "あいぼうなし",  // S_NO_PARTNER
    "たまごをえらぶ",  // S_PICK_EGG
    "おみせ",  // S_GO_SHOP
    "%uゲーム %uかち",  // S_REPORT_FMT
    "+%ld ポイント",  // S_REPORT_PTS_FMT
    "しんきろく！",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "スマホ: TamaPokeにつなぐ",  // S_WIFI_HINT1
    "192.168.4.1をひらく",  // S_WIFI_HINT2
    "Wi-Fi ほぞん！",  // S_WIFI_SAVED
    "チェスよみこみ...",  // S_SYNCING
    "つうしんエラー",  // S_SYNC_FAIL
    "しんねんおめでとう",  // S_HOL_NEWYEAR
    "しゅんせつ おめでとう！",  // S_HOL_CNY
    "ランタンまつり！",  // S_HOL_LANTERN
    "ハッピーバレンタイン！",  // S_HOL_VALENTINE
    "イースターだよ！",  // S_HOL_EASTER
    "きょうは ははのひ！",  // S_HOL_MOTHER
    "たんごのせっく！",  // S_HOL_DRAGONBOAT
    "きょうは ちちのひ！",  // S_HOL_FATHER
    "ハッピーカナダデー！",  // S_HOL_CANADA
    "おつきみだよ！",  // S_HOL_MIDAUTUMN
    "かんしゃさいだよ！",  // S_HOL_THANKSGIVING
    "ハッピーハロウィン！",  // S_HOL_HALLOWEEN
    "メリークリスマス！",  // S_HOL_CHRISTMAS
    "たんじょうびだね %s！",  // S_HOL_BIRTHDAY
    "%sずかんコンプ",  // S_REGION_DONE_FMT
    "+%dpt いろちがいたまご",  // S_REGION_REWARD_FMT
    "ひかるでんせつ",  // S_ITEM_EGG_REGION
    "あめ だいすき！",  // S_WX_LIKE_RAIN
    "あめは きらい...",  // S_WX_HATE_RAIN
    "ゆきだ わーい",  // S_WX_LIKE_SNOW
    "ぶるぶる...さむい",  // S_WX_COLD
    "おひさま ぽかぽか！",  // S_WX_LIKE_SUN
    "きょうのほすう %lu",  // S_STEPS_FMT
    "アルバム",  // S_ALBUM
    "アルバム %d",  // S_ALBUM_FMT
    "おもいでは まだ",  // S_ALBUM_EMPTY
    "まきばで いんたい",  // S_END_FAREWELL
    "にげた",  // S_END_RUNAWAY
    "おわかれ",  // S_END_RELEASE
    "まきばへ",  // S_END_FARM
    "おっとり",  // S_NAT_EASY
    "くいしんぼ",  // S_NAT_GLUTTON
    "あそびずき",  // S_NAT_PLAYFUL
    "きれい",  // S_NAT_TIDY
    "ねぼう",  // S_NAT_LAZY
    "おはよう！",  // S_SAY_MORNING
    "ねむくなってきた...",  // S_SAY_NIGHT
    "きのみ たべたい...",  // S_SAY_HUNGRY
    "おふろかな？",  // S_SAY_DIRTY
    "あそんでよ！",  // S_SAY_BORED
    "くたくた...",  // S_SAY_TIRED
    "%uかいも かったね！",  // S_SAY_CHESS_WIN_FMT
    "きのうのチェス おつかれ！",  // S_SAY_CHESS_PLAYED
    "%s だいすき！",  // S_SAY_LOVE
    "やあ！",  // S_SAY_HI
    "おなかが ぐーぐー",  // S_SAY_GLUTTON
    "あそぼう！",  // S_SAY_PLAYFUL
    "きれいなのが すき",  // S_SAY_TIDY
    "あと5ふんだけ...",  // S_SAY_LAZY
    "きょうも しあわせ",  // S_SAY_EASY
    "リボン",  // S_ACC_BOW
    "おはな",  // S_ACC_FLOWER
    "ぼうし",  // S_ACC_CAP
    "まじょぼうし",  // S_ACC_WITCH
    "ハット",  // S_ACC_TOPHAT
    "おうかん",  // S_ACC_CROWN
    "アクセサリー",  // S_ACCESSORIES
    "もってる",  // S_OWNED
    "つけてる",  // S_WEARING
    "つけた！",  // S_PUT_ON
    "はずした",  // S_TAKE_OFF
    "%sが あそびにきた！",  // S_VISIT_FMT
    "バックアップなし",  // S_NO_BACKUP
    "バックアップから もどす？",  // S_RESTORE_Q
    "もどしてる...",  // S_RESTORING
    "きもちいい～",  // S_SAY_STROKE
    "しゅうかく！",  // S_HARVEST
    "+%u pt",  // S_HARVEST_PTS_FMT
    "えへへ～",  // S_SAY_HEAD
    "きゃっきゃっ！",  // S_SAY_BELLY
    "あはは くすぐったい！",  // S_SAY_TICKLE
    "もう やめてよ！",  // S_SAY_ANNOYED
    "くるくる",  // S_SAY_SPIN
    "おいしい",  // S_SAY_YUM
    "たのしい！",  // S_SAY_FUN
    "*う～んと のび*",  // S_SAY_STRETCH
    "くすりを のんだよ！",  // S_SAY_SELFMED
    "ふかのくすり",  // S_ITEM_POTION_HATCH
    "いまは いらない",  // S_CANT_USE
    "ロック",  // S_REGION_LOCKED
    "たまごのポケモンを ぜんぶとうろく",  // S_UNLOCK_HINT
    "つぎのちほう！",  // S_REGION_UNLOCK
    "げんきが %u%% へりにくい",  // S_FX_STA_FMT
    "ごきげんが %u%% へりにくい",  // S_FX_VIT_FMT
    "びょうきが %u%% へる",  // S_FX_RES_FMT
    "%u/%u",  // S_DATE_FMT
    "日",  // S_WD_0
    "月",  // S_WD_1
    "火",  // S_WD_2
    "水",  // S_WD_3
    "木",  // S_WD_4
    "金",  // S_WD_5
    "土",  // S_WD_6
    "きろく",  // S_STATS
    "そだてた",  // S_ST_RAISED
    "ずかん",  // S_ST_DEX
    "キラキラ",  // S_ST_SHINY
    "ひらいたちほう",  // S_ST_UNLOCKED
    "そろったちほう",  // S_ST_DONE
    "れんぞくきろく",  // S_ST_STREAK
    "メダル",  // S_ST_MEDALS
    "ほすう",  // S_ST_STEPS
    "チェスポイント",  // S_ST_CHESS
    "まきば",  // S_ST_FARM
    "タッチ: みる",  // S_TAP_OPEN
    "よみこむ",  // S_SYNC_NOW
    "まだ ふえてない",  // S_SYNC_NONE
    "chess.comのなまえも せってい",  // S_WIFI_HINT3
    "WI-FIで chess.comを せってい",  // S_NEED_CHESS
    "10,000ぽ！ +10ポイント",  // S_SAY_STEP_BONUS
    "なにする？",  // S_HUB_TITLE
    "たいかい",  // S_HUB_SPORTS
    "メガストーンをゲット",  // S_HUB_SPORTS_HINT
    "ねてるよ...",  // S_ASLEEP
    "みぎへスワイプ:もどる",  // S_SWIPE_R_BACK
    "メガストーン",  // S_ITEM_MEGA_STONE
    "メガ%s%s",  // S_MEGA_NAME_FMT
    "メガシンカなし",  // S_MEGA_NO_FORM
    "もうメガシンカ",  // S_MEGA_ALREADY
    "メガシンカした！",  // S_SAY_MEGA
    "もとにもどった",  // S_SAY_MEGA_END
    "100mダッシュ",  // S_EV_SPRINT
    "ハードル",  // S_EV_HURDLES
    "50mすいえい",  // S_EV_SWIM
    "はばとび",  // S_EV_LONGJUMP
    "たかとび",  // S_EV_HIGHJUMP
    "はやさが だいじ",  // S_HOW_SPRINT
    "すばやさと ジャンプ",  // S_HOW_HURDLES
    "すばやさと スタミナ",  // S_HOW_SWIM
    "ちからと すばやさ",  // S_HOW_LONGJUMP
    "ちからが だいじ",  // S_HOW_HIGHJUMP
    "おす:はじめる",  // S_TAP_START
    "ドン！",  // S_GO
    "きん！",  // S_GOLD
    "ぎん",  // S_SILVER
    "どう",  // S_BRONZE
    "メガストーン ゲット！",  // S_GOT_STONE
    "きょうは もうゲットした",  // S_STONE_TODAY
    "%u.%u秒",  // S_SECS_FMT
    "%u.%02u m",  // S_METERS_FMT
    "vs %sと%s",  // S_VS_FMT
    "つかれすぎ",  // S_TOO_TIRED
    "きみ",  // S_YOU
    "ボーナス: でんき・かくとう",  // S_BONUS_SPRINT
    "ボーナス: かくとう・むし",  // S_BONUS_HURDLES
    "ボーナス:みず・こおり",  // S_BONUS_SWIM
    "ボーナス: かくとう・ひこう",  // S_BONUS_LONGJUMP
    "ボーナス: ひこう・エスパー",  // S_BONUS_HIGHJUMP
    "きみ +%u%%",  // S_BONUS_UP_FMT
    "きみ -%u%%",  // S_BONUS_DOWN_FMT
    "くさむらに: ",  // S_GRASS_FOUND
    "スマホほすうコード",  // S_ST_PHONE
    "おもりあげ",  // S_EV_LIFT
    "いわのぼり",  // S_EV_CLIMB
    "とびこみ",  // S_EV_DIVE
    "スケート",  // S_EV_SKATE
    "せいかリレー",  // S_EV_TORCH
    "トレイルラン",  // S_EV_TRAIL
    "ちからが だいじ",  // S_HOW_LIFT
    "ちからと すばやさ",  // S_HOW_CLIMB
    "テクニックが だいじ",  // S_HOW_DIVE
    "はやさが だいじ",  // S_HOW_SKATE
    "スタミナが だいじ",  // S_HOW_TORCH
    "ぜんぶ すこしずつ",  // S_HOW_TRAIL
    "ボーナス: かくとう・はがね・いわ",  // S_BONUS_LIFT
    "ボーナス: いわ・じめん・むし",  // S_BONUS_CLIMB
    "ボーナス: みず・エスパー・ひこう",  // S_BONUS_DIVE
    "+こおり・フェアリー",  // S_BONUS_SKATE
    "+ほのお・ドラゴン",  // S_BONUS_TORCH
    "ボーナス: あく・ゴースト・どく",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u.%u てん",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "ジム",  // S_GYMS
    "%sジム",  // S_GYMS_TITLE_FMT
    "バッジ %u/8",  // S_BADGES_FMT
    "リーグ",  // S_LEAGUE
    "チャンプ",  // S_CHAMPION
    "スワイプ: ちほう",  // S_GYMS_HINT
    "バッジを 8こ あつめてね",  // S_LEAGUE_LOCKED
    "きょうは ちょうせんずみ",  // S_GYM_TRIED
    "まえの バッジが ひつよう",  // S_GYM_NEED_BADGE
    "まきばに2ひき ひつよう",  // S_NEED_FARM2
    "してんのう",  // S_ELITE
    "チャンプ",  // S_CHAMP_ROLE
    "ちょうせん",  // S_CHALLENGE
    "もういちど",  // S_REMATCH
    "えらぶ: 2",  // S_PICK_TWO
    "つぎへ",  // S_NEXT
    "チーム",  // S_LINEUP
    "タッチで いれかえ",  // S_LINEUP_HINT
    "スタート",  // S_START
    "%s  ラウンド%u/3",  // S_ROUND_FMT
    "かった！",  // S_ROUND_WON
    "まけた",  // S_ROUND_LOST
    "タッチ: つぎへ",  // S_TAP_NEXT
    "%sを ゲット！",  // S_GOT_BADGE_FMT
    "おまけ: %s",  // S_ALSO_GOT_FMT
    "まけちゃった... またあした！",  // S_GYM_LOST
    "チャンピオン",  // S_LEAGUE_WON
    "リーグは おわり。またあした！",  // S_LEAGUE_LOST
    "ノーマル",  // S_TY_NORMAL
    "ほのお",  // S_TY_FIRE
    "みず",  // S_TY_WATER
    "くさ",  // S_TY_GRASS
    "でんき",  // S_TY_ELECTRIC
    "こおり",  // S_TY_ICE
    "かくとう",  // S_TY_FIGHTING
    "どく",  // S_TY_POISON
    "じめん",  // S_TY_GROUND
    "ひこう",  // S_TY_FLYING
    "エスパー",  // S_TY_PSYCHIC
    "むし",  // S_TY_BUG
    "いわ",  // S_TY_ROCK
    "ゴースト",  // S_TY_GHOST
    "ドラゴン",  // S_TY_DRAGON
    "あく",  // S_TY_DARK
    "はがね",  // S_TY_STEEL
    "フェアリ",  // S_TY_FAIRY
    "バッジ %uこ",  // S_BADGES_TOTAL_FMT
    "あそび",  // S_HUB_FUN
    "つり・はたけ・ほる...",  // S_HUB_FUN_HINT
    "あそび  %ld",  // S_FUN_TITLE_FMT
    "はたけ",  // S_FUN_GARDEN
    "つり",  // S_FUN_FISH
    "ほりだし",  // S_FUN_MINE
    "おたから",  // S_FUN_QUEST
    "くさ むし じめん どく フェアリー",  // S_NEED_GARDEN
    "みず こおり ドラゴン",  // S_NEED_FISH
    "いわ はがね かくとう ほのお",  // S_NEED_MINE
    "ノーマル ひこう でんき エスパーなど",  // S_NEED_QUEST
    "%uひきいける",  // S_FUN_WHO_FMT
    "%u pt",  // S_PTS_COST_FMT
    "チェスで かった: ラッキー2ばい！",  // S_LUCK_WON
    "チェスした: おまけ+1",  // S_LUCK_PLAYED
    "チェスをすると ラッキー！",  // S_LUCK_NONE
    "だれがいく？",  // S_WHO_GOES
    "たからさがしに おでかけ",  // S_AWAY
    "あと%uふん",  // S_MIN_LEFT_FMT
    "あと%uじかん",  // S_HOURS_LEFT_FMT
    "%uこ とれる",  // S_RIPE_FMT
    "かえってきた！",  // S_QUEST_BACK
    "うえる",  // S_PLANT
    "みずやり",  // S_WATER
    "しゅうかく",  // S_REAP
    "みずやった",  // S_WATERED
    "とれる！",  // S_RIPE
    "じかんが わからない",  // S_TIME_UNSET
    "なげる",  // S_CAST
    "かかるまで まってね...",  // S_WAIT_BITE
    "いま！タッチ",  // S_BITE
    "おおものだ！",  // S_GREAT_CATCH
    "ちいさいのが つれた",  // S_SMALL_CATCH
    "ほる",  // S_DIG
    "いわを タッチ！",  // S_TAP_ROCK
    "しゅっぱつ",  // S_GO_OUT
    "1じかんで もどる",  // S_BACK_IN_HOUR
    "うけとる",  // S_CLAIM
    "もう だれかが でかけてる",  // S_QUEST_BUSY
    "ゲット！",  // S_LOOT
    "ちからのみ",  // S_ITEM_FRUIT_STA
    "ねばりのみ",  // S_ITEM_FRUIT_RES
    "すばやさのみ",  // S_ITEM_FRUIT_VIT
    "きんのみ",  // S_ITEM_FRUIT_GOLD
    "さかな",  // S_ITEM_FISH
    "しんじゅ",  // S_ITEM_PEARL
    "メガのかけら",  // S_ITEM_SHARD
    "みずのたまご",  // S_ITEM_EGG_WATER
    "かせきたまご",  // S_ITEM_EGG_FOSSIL
    "きょうは まんぷく: おやつだけ",  // S_FRUIT_FULL
    "かけら10こで メガストーン",  // S_SHARD_AUTO
    "ちから +3",  // S_FRUIT_STA_UP
    "ねばり +3",  // S_FRUIT_RES_UP
    "はやさ +3",  // S_FRUIT_VIT_UP
    "ぜんぶ+3 うれしい！",  // S_FRUIT_GOLD_UP
    "うれしい！",  // S_PEARL_HAPPY
    "おなかいっぱい！",  // S_FISH_YUM
    "まきば",  // S_HUB_FARM
    "%uひき",  // S_FARM_SUB_FMT
    "もどす",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "とくい: %s・%s",  // S_GOOD_AT_FMT
    "HP%u こうげき%u ぼうぎょ%u はやさ%u",  // S_BASE_FMT
    "ちから%u ねばり%u はやさ%u",  // S_TRAIN_FMT
    "ほかの なかまを ためすか",  // S_GYM_TIP1
    "きのみで きたえよう",  // S_GYM_TIP2
    "バッジ",  // S_ST_BADGES
    "リーグゆうしょう",  // S_ST_CHAMP
    "みつけたもの",  // S_ST_FUN
    "%u時間",  // S_HOURS_FMT
    "%uふん",  // S_MINS_FMT
    "%uポイントでかう？",  // S_BUY_FOR_FMT
    "%u pt つかう？",  // S_SPEND_Q_FMT
    "ポイント  %ld",  // S_BOOK_FMT
    "こんしゅう",  // S_THIS_WEEK
    "チェス +%u (%uかち)",  // S_BOOK_CHESS_FMT
    "さんぽ +%u  そのた +%u",  // S_BOOK_IN_FMT
    "おみせ -%u あそび -%u",  // S_BOOK_OUT_FMT
    "せんしゅう: +%u  -%u",  // S_BOOK_LAST_FMT
    "ポイントは ほとんど チェスから！",  // S_BOOK_CHESS_TOP
    "チェスで もっと ためよう",  // S_BOOK_MORE_CHESS
    "せんしゅう",  // S_WEEK_BANNER
    "チェス +%u、つかった %u",  // S_WEEK_SUM_FMT
    "ホッケー",  // S_HOCKEY_BANNER
    "きょう %uふん、+%uポイント",  // S_HOCKEY_FMT
    "きょう %uふん (もうMAX)",  // S_HOCKEY_MAX_FMT
    "ともだち",  // S_HUB_LINK
    "ボードを ちかづけて",  // S_HUB_LINK_HINT
    "ともだちを さがしてる...",  // S_LINK_WAITING
    "まだ だれもいない",  // S_LINK_NOBODY
    "タッチ: ともだちに",  // S_LINK_TAP
    "ともだち つながった",  // S_LINK_FRIEND_OK
    "ともだち",  // S_LINK_FRIEND
    "つなぎなおす",  // S_LINK_REPAIR
    "とおすぎ",  // S_LINK_FAR
    "こうしんが いる",  // S_LINK_UPDATE
    "%sのトレーナー",  // S_LINK_ASK_FMT
    "ともだちに？",  // S_LINK_ASK2
    "ともだちに なりたいって",  // S_LINK_ASKED2
    "「はい」を まってる...",  // S_LINK_WAIT_YES
    "どっちも おなじ？",  // S_LINK_CODE_HINT
    "%sと ともだちに！",  // S_LINK_DONE_FMT
    "しっぱい... もういちど！",  // S_LINK_FAIL
    "ことわられた",  // S_LINK_SAID_NO
    "つなぎなおす？",  // S_LINK_REPAIR_Q
    "ともだちが いっぱい",  // S_LINK_FULL
    "あそぶ",  // S_FR_PLAY
    "いっしょに ぴょんぴょん",  // S_FR_PLAY_SUB
    "ギフト",  // S_FR_GIFT
    "バッグから",  // S_FR_GIFT_SUB
    "レース",  // S_FR_RACE
    "たいかいの しゅもく",  // S_FR_RACE_SUB
    "ジム",  // S_FR_GYM
    "きみ2 + ともだち1",  // S_FR_GYM_SUB
    "しゃしん",  // S_FR_PHOTO
    "いま %uまい",  // S_FR_PHOTO_SUB_FMT
    "ともだち こうしんがいる",  // S_FR_OLD
    "ふたりで ポケモンにタッチ！",  // S_FR_HIFIVE_HINT
    "ハイタッチ！",  // S_FR_HIFIVE
    "なにをあげる？",  // S_FR_GIFT_PICK
    "バッグが からっぽ",  // S_FR_GIFT_EMPTY
    "これを あげる？",  // S_FR_GIFT_Q
    "あいてを まってる...",  // S_FR_GIFT_WAIT
    "%sから",  // S_FR_GIFT_IN_FMT
    "%sを もらう？",  // S_FR_GIFT_IN2_FMT
    "とどけたよ！",  // S_FR_GIFT_SENT
    "うけとられず: バッグに もどった",  // S_FR_GIFT_BACK
    "%sゲット！",  // S_FR_GIFT_GOT_FMT
    "%s: レースしよう",  // S_FR_RACE_IN_FMT
    "%s: ジムへいこう",  // S_FR_GYM_IN_FMT
    "%s - いく？",  // S_FR_GO_Q_FMT
    "ともだちを まってる...",  // S_FR_WAIT_FRIEND
    "ともだちは いそがしい",  // S_FR_BUSY
    "あいてのポケモンは いま いけない",  // S_FR_CANT
    "ともだちが かえった",  // S_FR_GONE
    "まきばから 1ぴき えらぶ",  // S_PICK_ONE
    "ふたりでかった！",  // S_FR_WON
    "こんかいは まけた",  // S_FR_LOST
    "しゃしんは まだ",  // S_FR_NO_PHOTOS
    "はしる",  // S_FR_RUN
    "キャッチ",  // S_FR_CATCH
    "ダンス！",  // S_FR_DANCE
    "あう",  // S_LINK_TITLE
    "あう・おてがみ",  // S_HUB_FRIENDS_SUB
    "はがき・ギフトなど",  // S_ML_READY
    "まず1かい あってね",  // S_ML_NEED_MEET
    "ともだちは まだ",  // S_ML_NO_FRIENDS
    "つうしん",  // S_ML_SYNC
    "すぐ つうしん",  // S_ML_SYNCING
    "おでかけ",  // S_ML_VISIT
    "あいぼうを おくる",  // S_ML_VISIT_SUB
    "はがき",  // S_ML_CARD
    "ポケモンが とどけるよ",  // S_ML_CARD_SUB
    "ギフト",  // S_ML_GIFT
    "%uこ とどけてる",  // S_ML_ONWAY_FMT
    "だれが とどける？",  // S_ML_PICK_MSGR
    "なんて かく？",  // S_ML_PICK_PHRASE
    "えを えらぼう",  // S_ML_PICK_STICKER
    "%sが とどけるよ",  // S_ML_CARRIES_FMT
    "おくる？",  // S_ML_SEND_Q
    "%sへ いく？",  // S_ML_VISIT_Q_FMT
    "おくった！ つぎの つうしんで とどくよ",  // S_ML_SENT
    "てがみが いっぱい。まってね",  // S_ML_FULL
    "おでかけは またあした",  // S_ML_LIMIT
    "%sから:",  // S_ML_FROM_CARD_FMT
    "%sから ギフト:",  // S_ML_FROM_GIFT_FMT
    "%sの %sが あそびにきた！",  // S_ML_VISITED_FMT
    "ギフトが バッグに もどってきた",  // S_ML_BACK
    "タッチでひらく",  // S_ML_TAP
    "ハロー！",  // S_PH_HELLO
    "あいたいな",  // S_PH_MISS
    "あそぼう！",  // S_PH_PLAY
    "またあした！",  // S_PH_TOMORROW
    "おはよう！",  // S_PH_MORNING
    "いいゆめみてね",  // S_PH_DREAMS
    "ありがとう！",  // S_PH_THANKS
    "がんばって！",  // S_PH_CHEER
    "ハッピーバースデー",  // S_PH_BIRTHDAY
    "たのしい いちにち！",  // S_PH_HAPPY
    "きょうチェスで かった！",  // S_PH_CHESS
    "ポケモンが しんかした！",  // S_PH_EVOLVED
    "セーブ",  // S_BACKUP
    "セーブする",  // S_BK_SAVE
    "バックアップする？",  // S_BK_SAVE_Q
    "セーブした！",  // S_BK_SAVED
    "セーブしっぱい",  // S_BK_FAIL
    "ごほうび",  // S_REWARD_BANNER
    "+%uポイント (きょう%u)",  // S_REWARD_FMT
    "ホッケー +%u  ごほうび +%u",  // S_BOOK_EXTRA_FMT
    "ねてるあいだは しんかできない",  // S_EVO_ASLEEP
    "つぎのすがたは まきばに いるよ",  // S_EVO_FARM
    "まちを かえたよ",  // S_PLACE_OK
    "まち みつからない",  // S_PLACE_BAD
    "ねばりアップ",  // S_ITEM_POTION_END
    "大",  // S_VOL_HIGH
    "中",  // S_VOL_MED
    "小",  // S_VOL_LOW
    "%uじかん%uふんで Lv.%u",  // S_NEXT_LVL_H_FMT
    "まず WI-FIを せってい",  // S_ML_NO_WIFI
    "ポケモンを 10ぴき とうろく",  // S_UNLOCK_EASY_HINT
    "ミント",  // S_ITEM_MINT
    "おなじポケモンが まきばにいる",  // S_FARM_HAS_ONE
    "こうかん",  // S_FR_TRADE
    "まきばの ポケモンを こうかん",  // S_FR_TRADE_SUB
    "%sが こうかんしたいって",  // S_FR_TRADE_IN_FMT
    "こうかん！",  // S_FR_TRADE_GO
    "%sが きた！",  // S_FR_TRADE_GOT_FMT
    "こんかいは こうかんなし",  // S_FR_TRADE_NO
    "%sは もう もってる",  // S_FR_TRADE_HAS_FMT
    "ちがう ポケモンを えらんでね",  // S_FR_TRADE_SAME
    "いろちがいアメ",  // S_ITEM_SHINY_CANDY
    "%sが いろちがいに なった！",  // S_SHINY_NOW_FMT
    "いろちがいの すがたが ない",  // S_NO_SHINY_ART
    "おうちに さそう",  // S_G_INVITE
    "さそえるよ",  // S_G_READY
    "%sの へんじは %uじまで",  // S_G_WAIT_FMT
    "%sの へんじまち",  // S_G_LATE_FMT
    "%sが あそびに きてるよ",  // S_G_STAYING_FMT
    "%sは またこんど",  // S_G_DECLINED_FMT
    "あと%uじかん",  // S_G_AGAIN_FMT
    "%sは いどう中",  // S_G_TRAVEL_FMT
    "%s あと%u時間",  // S_G_AT_FMT
    "%sは %sの家",  // S_G_AWAY_FMT
    "いちにち あそぶ",  // S_G_STAY
    "おとまり",  // S_G_NIGHT
    "いっしょに おしごと",  // S_G_WORK
    "きょうの %uじに かえる",  // S_G_TODAY_FMT
    "あしたの %uじに かえる",  // S_G_TOMORROW_FMT
    "あさっての %uじに かえる",  // S_G_LATER_FMT
    "%uじから",  // S_G_FROM_FMT
    "%sを さそう？",  // S_G_ASK_FMT
    "%sから ポケモンに おさそい！",  // S_G_INVITED_FMT
    "えらぶ",  // S_G_PICK
    "またこんど",  // S_G_NEXT_TIME
    "%sを %sの家へ？",  // S_G_GO_FMT
    "あたらしい あいぼう",  // S_G_NEW_COMP
    "こうたいできる なかまが いないよ",  // S_G_NEED_COMP
    "%sの %sが あそびに きた！",  // S_GS_WELCOME
    "またね！",  // S_GS_BYE
    "ともだちと あそびたいな",  // S_GS_WAIT
    "ただいま！",  // S_GS_BACK
    "%uかい ゴールしたよ！",  // S_GS_GOALS
    "あかりのそばで ねたよ",  // S_GS_BEDS
    "れんがを %uこ つんだよ！",  // S_GS_BRICKS
    "チームの おくりもの: %s",  // S_COOP_GIFT_FMT
    "きょうの おくりものは おしまい",  // S_COOP_GIFT_DONE
    "ここは もう かってるよ",  // S_COOP_HAD
    "けしき",  // S_VIEW_SCENE
    "にわ",  // S_VIEW_YARD
    "はじめまして",  // S_REL_STRANGER
    "しりあい",  // S_REL_KNOWN
    "なかよし",  // S_REL_FRIEND
    "ずっといっしょ",  // S_REL_CLOSE
    "ここにおく",  // S_NEST_PUT
    "あと %uにち",  // S_NEST_DAYS_FMT
    "うまれるよ！タッチしてね",  // S_NEST_READY
    "もう 3こ おいてあるよ",  // S_NEST_FULL
    "あたらしいこは つぎのちほうで",  // S_NEST_LOCKED
    "たまごを みつけた！",  // S_NEST_FOUND
    "1にち はやくなったよ",  // S_NEST_POTION
    "きょうは もうつかったよ",  // S_NEST_TODAY
    "タッチしてね",  // S_NEST_TAP
    "にわに たまごが ないよ",  // S_NEST_NONE
    "どの たまごに？",  // S_NEST_WHICH
    "おこしても いい？",  // S_NEST_WAKE
    "さいごの こが のこるよ",  // S_NEST_LAST
    "この たまごを あける？",  // S_NEST_OPEN
    "もう いないよ",  // S_NEST_NONEW
    "たまごを 3こ どうぞ！",  // S_NEST_GIFT
    "バッグに いれたよ",  // S_NEST_BAG
    "まっている たまご",  // S_NEST_ROW
    "はじめて！",  // S_HATCH_NEW
    "ふつう",  // S_RAR_COMMON
    "レア",  // S_RAR_RARE
    "でんせつ",  // S_RAR_LEGEND
    "あかちゃんは まきばへ",  // S_HATCH_FARM
    "%sが もういるよ",  // S_HATCH_WHY_FMT
    "おうちに かえる？",  // S_TRIP_HOME_Q
    "いちにち あるくよ",  // S_TRIP_DAY
    "あしたの あさ 7じに つくよ",  // S_TRIP_TMRW
    "きょうの あさ 7じに つくよ",  // S_TRIP_TODAY
    "かえる",  // S_TRIP_HOME
    "まだ あそぶ",  // S_TRIP_STAY
    "おうちへ かえるところ",  // S_TRIP_GOING
    "たびを つづける",  // S_TRIP_KEEP
    "たびに でかける？",  // S_TRIP_GO_Q
    "まいあさ あたらしい ばしょ",  // S_TRIP_GO_HINT
    "ちずが まだ ないよ",  // S_TRIP_NO_MAPS
    "ちずが ふるいよ",  // S_TRIP_OLD_MAPS
    "とうちゃく！",  // S_TRIP_HERE
    "おうちに ついた！",  // S_TRIP_BACK
    "はれ",  // S_SKY_CLEAR
    "くもり",  // S_SKY_CLOUDY
    "きり",  // S_SKY_FOG
    "あめ",  // S_SKY_RAIN
    "ゆき",  // S_SKY_SNOW
    "かみなり",  // S_SKY_STORM
    "ひる",  // S_SKY_DAY
    "ゆうがた",  // S_SKY_DUSK
    "よる",  // S_SKY_NIGHT
    "あさ",  // S_SKY_DAWN
    "スタンプ ゲット！",  // S_STAMP_NEW
    "スタンプは もう あるよ",  // S_STAMP_HAD
    "ちずちょう",  // S_HUB_MAPBOOK
    "スタンプ %u",  // S_STAMPS_TOTAL_FMT
    "スタンプ %u/%u",  // S_MAP_STAMPS_FMT
    "まだ ひらいてない",  // S_MAP_LOCKED
    "はがきは まだ",  // S_MAP_NO_CARDS
    "タッチ: はがき",  // S_MAP_HINT
    "ヒスイ",  // S_MAP_ZONE5
    "たまごから うまれたら けしき",  // S_VIEW_EGGS
    "おうちに ついたら けしき",  // S_VIEW_TRIP
    "SDカードを さしなおしてね",  // S_TRIP_CHECK_SD
    "SDを いれて つけなおしてね",  // S_TRIP_RESTART
    "りょこうの ちず %d/%d",  // S_TRIP_PACKS
    "%s が ない",  // S_TRIP_MISSING
    "%s が ふるい",  // S_TRIP_UPDATE
    "もう ないよ",  // S_NONE
    "きょうは まんぷく",  // S_FRUIT_FULL_FARM
    "ボイス",  // S_VZ_TITLE
    "おしながら はなす",  // S_VZ_HOLD
    "はなすと おわり",  // S_VZ_REC
    "もうすこし ながく おして",  // S_VZ_SHORT
    "タップで きく",  // S_VZ_TAP
    "とりなおす",  // S_VZ_AGAIN
    "おくる",  // S_VZ_SEND
    "まえの ボイス",  // S_VZ_LAST
    "おとを オンにしてね",  // S_VZ_MUTE
    "ろくおん できない",  // S_VZ_NOMIC
    "%sの ボイス",  // S_VZ_FROM_FMT
    "じぶん: %s",  // S_ME_FMT
    "じぶんの なまえ:",  // S_MY_NAME
    "ニックネーム:",  // S_NICK
    "ともだちにも とどくよ",  // S_NAME_SAVED
    "ほぞん できなかった",  // S_NAME_FAIL
    "あそぶ時間",  // S_PT_TITLE
    "おとなのコードをきめて",  // S_PT_CHOOSE
    "もういちど",  // S_PT_AGAIN
    "おとなのコード",  // S_PT_CODE
    "コードがちがうよ",  // S_PT_MISMATCH
    "コードがちがうよ",  // S_PT_WRONG
    "1ふんまってね",  // S_PT_WAIT
    "べつのコードにしてね",  // S_PT_OTHER
    "あそぶ",  // S_PT_PLAY
    "やすみ",  // S_PT_REST
    "すぐやすみ",  // S_PT_NOW
    "はじめる",  // S_PT_START
    "やめる",  // S_PT_STOP
    "コードをかえる",  // S_PT_CHG
    "タイマー スタート",  // S_PT_STARTED
    "タイマー おわり",  // S_PT_STOPPED
    "コードをほぞん",  // S_PT_CODE_OK
    "あと5ふんだよ",  // S_PT_WARN5
    "あと1ふんだよ",  // S_PT_WARN1
    "おやすみ時間",  // S_PT_REST_TITLE
    "あと%uふん",  // S_PT_BACK_M_FMT
    "あと%u時間%uふん",  // S_PT_BACK_HM_FMT
    "あと%u時間",  // S_PT_BACK_H_FMT
    "あそべるよ!",  // S_PT_DONE
    "%u時間%uふん",  // S_PT_HM_FMT
  },
  // ---------------- KO ----------------
  {
    "진화 중!",  // S_EVOLVING
    "냠냠!",  // S_EATING
    "마음에 들어해요!",  // S_LIKES
    "배고파요!",  // S_HUNGRY
    "목욕이 필요해요!",  // S_NEEDS_BATH
    "지쳤어요...",  // S_EXHAUSTED
    "슬퍼해요...",  // S_SAD
    "조금 통통해요...",  // S_CHUBBY
    "이로치예요!!",  // S_IS_SHINY
    "행복해요",  // S_HAPPY
    "고마워! 농장에서 만나요",  // S_FAREWELL
    "가출했어요...",  // S_RUNAWAY
    "잘 가! 손을 흔들며...",  // S_GOODBYE
    "알",  // S_EGG_HDR
    "전설의 알!?",  // S_EGG_LEGEND
    "희귀한 알!",  // S_EGG_RARE
    "알을 톡톡...",  // S_EGG_TOUCH
    "움직여요!",  // S_EGG_MOVES
    "거의 다 됐어요!",  // S_EGG_ALMOST
    "도감 %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s 놓아줄까요?",  // S_RELEASE_FMT
    "예",  // S_YES
    "아니오",  // S_NO
    "설정",  // S_SET_TIME
    "위로 밀기: 뒤로",  // S_CLOCK_CANCEL
    "언어",  // S_LANG_LABEL
    "메달!",  // S_MEDAL_BANNER
    "최고예요!",  // S_GREAT
    "%u일 연속!",  // S_STREAK_DAYS_FMT
    "연속 %u  최고 %u",  // S_STREAK_FMT
    "유대감",  // S_VIN
    "나이 %lu일",  // S_INFO_FMT
    "이름 탭: 이름변경",  // S_RENAME_HINT
    "능력",  // S_BATTLE
    "힘",  // S_STAT_ATK
    "체력",  // S_STAT_DEF
    "속도",  // S_STAT_SPE
    "무게",  // S_STAT_WGT
    "메달 %d/%d",  // S_MEDALS_FMT
    "탭: 뒤로",  // S_BACK
    "이름:",  // S_NAME
    "탭: 뒤로",  // S_DETAIL_BACK
    "포만",  // S_BAR_FOOD
    "기분",  // S_BAR_JOY
    "기력",  // S_BAR_ENE
    "청결",  // S_BAR_HYG
    "진행도",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u분 후 Lv.%u",  // S_NEXT_LVL_FMT
    "진화",  // S_EVO_LABEL
    "최종 형태",  // S_FINAL_FORM
    "진화 준비 완료!",  // S_EVO_READY
    "진화하려면 전부 40 이상",  // S_EVO_BLOCKED
    "%u일 %u시간 후 진화",  // S_EVO_IN_FMT
    "실수: %u",  // S_MISTAKES_FMT
    "소리 켬",  // S_SND_ON
    "소리 끔",  // S_SND_OFF
    "진화!",  // S_EVO_TAP
    "%s 농장에 가고 싶대요",  // S_FAREWELL_BTN
    "%s가 버려진 기분이래요...",  // S_RUNAWAY_BTN
    "진화할까요?",  // S_EVO_Q
    "형태 유지",  // S_EVO_KEEP
    "농장으로 보낼까요?",  // S_FAR_Q
    "농장으로",  // S_FAR_GO
    "계속 함께",  // S_FAR_STAY
    "스타터를 선택하세요",  // S_CHOOSE_STARTER
    "스프라이트 없음",  // S_NO_SPRITES
    "SD 카드에 넣어주세요",  // S_LOAD_SPRITES
    "아파요...",  // S_SICK
    "보관",  // S_COLLECT
    "놓아주기",  // S_RELEASE
    "농장 %u",  // S_FARM_FMT
    "농장이 비었어요",  // S_FARM_EMPTY
    "데려오기",  // S_SWAP
    "먼저 알을 부화시켜요",  // S_HATCH_FIRST
    "농장으로 출발!",  // S_TO_FARM
    "SD 카드가 필요해요",  // S_NEED_SD
    "관동",  // S_REGION_1
    "성도",  // S_REGION_2
    "호연",  // S_REGION_3
    "신오",  // S_REGION_4
    "하나",  // S_REGION_5
    "칼로스",  // S_REGION_6
    "알로라",  // S_REGION_7
    "가라르",  // S_REGION_8
    "팔데아",  // S_REGION_9
    "상점  %ld",  // S_SHOP_FMT
    "가방",  // S_BAG
    "사탕",  // S_ITEM_CANDY
    "약",  // S_ITEM_MEDICINE
    "힘 물약",  // S_ITEM_POTION_STR
    "속도 물약",  // S_ITEM_POTION_SPD
    "부적",  // S_ITEM_SHINY_CHARM
    "알",  // S_ITEM_EGG_COMMON
    "희귀한 알",  // S_ITEM_EGG_RARE
    "전설의 알",  // S_ITEM_EGG_LEGEND
    "샀어요!",  // S_BOUGHT
    "포인트가 부족해요",  // S_NO_POINTS
    "다 썼어요 - 상점",  // S_NONE_LEFT
    "완료!",  // S_USED
    "이미 최대예요",  // S_MAXED
    "안 아파요",  // S_NOT_SICK
    "다음 알에 쓰여요",  // S_CHARM_AUTO
    "파트너 없음",  // S_NO_PARTNER
    "알을 골라요",  // S_PICK_EGG
    "상점",  // S_GO_SHOP
    "%u판 %u승",  // S_REPORT_FMT
    "+%ld 포인트",  // S_REPORT_PTS_FMT
    "신기록!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "휴대폰: TamaPoke 연결",  // S_WIFI_HINT1
    "192.168.4.1 열기",  // S_WIFI_HINT2
    "Wi-Fi 저장됨",  // S_WIFI_SAVED
    "체스 동기화 중...",  // S_SYNCING
    "동기화 실패",  // S_SYNC_FAIL
    "새해 복 많이 받아!",  // S_HOL_NEWYEAR
    "즐거운 설날!",  // S_HOL_CNY
    "즐거운 대보름!",  // S_HOL_LANTERN
    "즐거운 밸런타인!",  // S_HOL_VALENTINE
    "즐거운 부활절!",  // S_HOL_EASTER
    "어머니날 축하해요!",  // S_HOL_MOTHER
    "즐거운 단오!",  // S_HOL_DRAGONBOAT
    "아버지날 축하해요!",  // S_HOL_FATHER
    "즐거운 캐나다 데이!",  // S_HOL_CANADA
    "즐거운 추석!",  // S_HOL_MIDAUTUMN
    "즐거운 추수감사절!",  // S_HOL_THANKSGIVING
    "즐거운 핼러윈!",  // S_HOL_HALLOWEEN
    "메리 크리스마스!",  // S_HOL_CHRISTMAS
    "생일 축하해 %s!",  // S_HOL_BIRTHDAY
    "%s 도감 완성!",  // S_REGION_DONE_FMT
    "+%d점  이로치 알!",  // S_REGION_REWARD_FMT
    "이로치 전설알",  // S_ITEM_EGG_REGION
    "비가 좋아!",  // S_WX_LIKE_RAIN
    "비는 싫어...",  // S_WX_HATE_RAIN
    "눈이다! 야호!",  // S_WX_LIKE_SNOW
    "덜덜... 추워",  // S_WX_COLD
    "햇살이 따뜻해!",  // S_WX_LIKE_SUN
    "오늘 걸음 %lu",  // S_STEPS_FMT
    "앨범",  // S_ALBUM
    "앨범 %d",  // S_ALBUM_FMT
    "아직 추억이 없어요",  // S_ALBUM_EMPTY
    "농장에서 은퇴했어요",  // S_END_FAREWELL
    "가출했어요",  // S_END_RUNAWAY
    "놓아줬어요",  // S_END_RELEASE
    "농장에 갔어요",  // S_END_FARM
    "느긋함",  // S_NAT_EASY
    "먹보",  // S_NAT_GLUTTON
    "개구쟁이",  // S_NAT_PLAYFUL
    "깔끔함",  // S_NAT_TIDY
    "게으름",  // S_NAT_LAZY
    "좋은 아침!",  // S_SAY_MORNING
    "슬슬 졸려...",  // S_SAY_NIGHT
    "나무열매 먹고 싶어...",  // S_SAY_HUNGRY
    "목욕할까?",  // S_SAY_DIRTY
    "나랑 놀아줘!",  // S_SAY_BORED
    "너무 피곤해...",  // S_SAY_TIRED
    "%u판이나 이겼네!",  // S_SAY_CHESS_WIN_FMT
    "어제 체스 잘했어!",  // S_SAY_CHESS_PLAYED
    "%s, 사랑해!",  // S_SAY_LOVE
    "안녕!",  // S_SAY_HI
    "배에서 꼬르륵~",  // S_SAY_GLUTTON
    "같이 놀자!",  // S_SAY_PLAYFUL
    "깨끗한 게 좋아",  // S_SAY_TIDY
    "5분만 더",  // S_SAY_LAZY
    "참 좋은 날이야",  // S_SAY_EASY
    "리본",  // S_ACC_BOW
    "꽃",  // S_ACC_FLOWER
    "모자",  // S_ACC_CAP
    "마녀 모자",  // S_ACC_WITCH
    "실크햇",  // S_ACC_TOPHAT
    "왕관",  // S_ACC_CROWN
    "액세서리",  // S_ACCESSORIES
    "보유",  // S_OWNED
    "착용 중",  // S_WEARING
    "착용!",  // S_PUT_ON
    "벗었어요",  // S_TAKE_OFF
    "%s 놀러 왔어요!",  // S_VISIT_FMT
    "백업이 없어요",  // S_NO_BACKUP
    "백업을 복원할까요?",  // S_RESTORE_Q
    "복원 중...",  // S_RESTORING
    "기분 좋아~",  // S_SAY_STROKE
    "농장 수확!",  // S_HARVEST
    "+%u점",  // S_HARVEST_PTS_FMT
    "헤헤~",  // S_SAY_HEAD
    "키득키득!",  // S_SAY_BELLY
    "하하, 간지러워!",  // S_SAY_TICKLE
    "에이, 그만해!",  // S_SAY_ANNOYED
    "빙글빙글!",  // S_SAY_SPIN
    "맛있어!",  // S_SAY_YUM
    "재밌어!",  // S_SAY_FUN
    "*기지개 쭉*",  // S_SAY_STRETCH
    "혼자 약 먹었어!",  // S_SAY_SELFMED
    "부화 물약",  // S_ITEM_POTION_HATCH
    "지금은 필요없어요",  // S_CANT_USE
    "잠김",  // S_REGION_LOCKED
    "알 포켓몬 모두 등록하기:",  // S_UNLOCK_HINT
    "새 지역 오픈!",  // S_REGION_UNLOCK
    "기력이 %u%% 천천히 줄어요",  // S_FX_STA_FMT
    "기분이 %u%% 천천히 줄어요",  // S_FX_VIT_FMT
    "아플 확률 %u%% 줄어요",  // S_FX_RES_FMT
    "%u월%u일",  // S_DATE_FMT
    "일",  // S_WD_0
    "월",  // S_WD_1
    "화",  // S_WD_2
    "수",  // S_WD_3
    "목",  // S_WD_4
    "금",  // S_WD_5
    "토",  // S_WD_6
    "기록",  // S_STATS
    "키운 수",  // S_ST_RAISED
    "도감",  // S_ST_DEX
    "이로치",  // S_ST_SHINY
    "열린 지역",  // S_ST_UNLOCKED
    "완성한 지역",  // S_ST_DONE
    "최고 연속",  // S_ST_STREAK
    "메달",  // S_ST_MEDALS
    "걸음 수",  // S_ST_STEPS
    "체스 포인트",  // S_ST_CHESS
    "농장",  // S_ST_FARM
    "탭: 열기",  // S_TAP_OPEN
    "지금 동기화",  // S_SYNC_NOW
    "새 게임 없음",  // S_SYNC_NONE
    "chess.com 이름도 설정",  // S_WIFI_HINT3
    "WI-FI에서 chess.com 이름 설정",  // S_NEED_CHESS
    "만 걸음 달성! +10점",  // S_SAY_STEP_BONUS
    "활동",  // S_HUB_TITLE
    "대회",  // S_HUB_SPORTS
    "이기면 메가스톤!",  // S_HUB_SPORTS_HINT
    "자는 중...",  // S_ASLEEP
    "오른쪽 밀기: 뒤로",  // S_SWIPE_R_BACK
    "메가스톤",  // S_ITEM_MEGA_STONE
    "메가%s%s",  // S_MEGA_NAME_FMT
    "메가진화 못해요",  // S_MEGA_NO_FORM
    "이미 메가진화",  // S_MEGA_ALREADY
    "메가진화했다!",  // S_SAY_MEGA
    "원래 모습으로!",  // S_SAY_MEGA_END
    "100m 달리기",  // S_EV_SPRINT
    "허들",  // S_EV_HURDLES
    "50m 수영",  // S_EV_SWIM
    "멀리뛰기",  // S_EV_LONGJUMP
    "높이뛰기",  // S_EV_HIGHJUMP
    "속도가 중요해요",  // S_HOW_SPRINT
    "속도와 점프력",  // S_HOW_HURDLES
    "속도와 체력",  // S_HOW_SWIM
    "힘과 속도",  // S_HOW_LONGJUMP
    "힘이 중요해요",  // S_HOW_HIGHJUMP
    "탭: 시작",  // S_TAP_START
    "출발!",  // S_GO
    "금메달!",  // S_GOLD
    "은메달",  // S_SILVER
    "동메달",  // S_BRONZE
    "메가스톤을 받았어요!",  // S_GOT_STONE
    "오늘 메가스톤은 받았어요",  // S_STONE_TODAY
    "%u.%u s",  // S_SECS_FMT
    "%u.%02u m",  // S_METERS_FMT
    "상대: %s, %s",  // S_VS_FMT
    "지쳤어요",  // S_TOO_TIRED
    "나",  // S_YOU
    "보너스: 전기, 격투",  // S_BONUS_SPRINT
    "보너스: 격투, 벌레",  // S_BONUS_HURDLES
    "보너스: 물, 얼음",  // S_BONUS_SWIM
    "보너스: 격투, 비행",  // S_BONUS_LONGJUMP
    "보너스: 비행, 에스퍼",  // S_BONUS_HIGHJUMP
    "나 +%u%%",  // S_BONUS_UP_FMT
    "나 -%u%%",  // S_BONUS_DOWN_FMT
    "풀숲에서 발견: ",  // S_GRASS_FOUND
    "휴대폰 걸음 코드",  // S_ST_PHONE
    "역도",  // S_EV_LIFT
    "암벽등반",  // S_EV_CLIMB
    "다이빙",  // S_EV_DIVE
    "스케이트",  // S_EV_SKATE
    "횃불 달리기",  // S_EV_TORCH
    "산길 달리기",  // S_EV_TRAIL
    "힘이 중요해요",  // S_HOW_LIFT
    "힘과 속도",  // S_HOW_CLIMB
    "기술이 중요해요",  // S_HOW_DIVE
    "속도가 중요해요",  // S_HOW_SKATE
    "체력이 중요해요",  // S_HOW_TORCH
    "골고루 필요해요",  // S_HOW_TRAIL
    "보너스: 격투, 강철, 바위",  // S_BONUS_LIFT
    "보너스: 바위, 땅, 벌레",  // S_BONUS_CLIMB
    "보너스: 물, 에스퍼, 비행",  // S_BONUS_DIVE
    "보너스: 얼음, 페어리",  // S_BONUS_SKATE
    "보너스: 불꽃, 드래곤",  // S_BONUS_TORCH
    "보너스: 악, 고스트, 독",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u.%u점",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "체육관",  // S_GYMS
    "%s 체육관",  // S_GYMS_TITLE_FMT
    "배지 %u/8",  // S_BADGES_FMT
    "리그",  // S_LEAGUE
    "챔피언",  // S_CHAMPION
    "밀기: 지역 바꾸기",  // S_GYMS_HINT
    "먼저 배지 8개를 모아요",  // S_LEAGUE_LOCKED
    "오늘은 이미 도전했어요",  // S_GYM_TRIED
    "이전 배지를 먼저 받아요",  // S_GYM_NEED_BADGE
    "농장에 2마리 필요",  // S_NEED_FARM2
    "사천왕",  // S_ELITE
    "챔피언",  // S_CHAMP_ROLE
    "도전",  // S_CHALLENGE
    "재도전",  // S_REMATCH
    "둘 골라요",  // S_PICK_TWO
    "다음",  // S_NEXT
    "출전 순서",  // S_LINEUP
    "내 포켓몬을 탭해 교체",  // S_LINEUP_HINT
    "시작",  // S_START
    "%s  라운드 %u/3",  // S_ROUND_FMT
    "이겼어요!",  // S_ROUND_WON
    "졌어요",  // S_ROUND_LOST
    "탭: 계속",  // S_TAP_NEXT
    "%s 획득!",  // S_GOT_BADGE_FMT
    "추가: %s",  // S_ALSO_GOT_FMT
    "졌어요. 내일 다시 도전!",  // S_GYM_LOST
    "챔피언!",  // S_LEAGUE_WON
    "리그 종료. 내일 다시 도전!",  // S_LEAGUE_LOST
    "노말",  // S_TY_NORMAL
    "불꽃",  // S_TY_FIRE
    "물",  // S_TY_WATER
    "풀",  // S_TY_GRASS
    "전기",  // S_TY_ELECTRIC
    "얼음",  // S_TY_ICE
    "격투",  // S_TY_FIGHTING
    "독",  // S_TY_POISON
    "땅",  // S_TY_GROUND
    "비행",  // S_TY_FLYING
    "에스퍼",  // S_TY_PSYCHIC
    "벌레",  // S_TY_BUG
    "바위",  // S_TY_ROCK
    "고스트",  // S_TY_GHOST
    "드래곤",  // S_TY_DRAGON
    "악",  // S_TY_DARK
    "강철",  // S_TY_STEEL
    "페어리",  // S_TY_FAIRY
    "배지 %u개",  // S_BADGES_TOTAL_FMT
    "놀이",  // S_HUB_FUN
    "낚시, 키우기, 캐기...",  // S_HUB_FUN_HINT
    "놀이  %ld",  // S_FUN_TITLE_FMT
    "과수원",  // S_FUN_GARDEN
    "낚시",  // S_FUN_FISH
    "광산",  // S_FUN_MINE
    "보물찾기",  // S_FUN_QUEST
    "풀 벌레 땅 독 페어리",  // S_NEED_GARDEN
    "필요: 물 얼음 드래곤",  // S_NEED_FISH
    "필요: 바위 강철 격투 불꽃",  // S_NEED_MINE
    "노말 비행 전기 에스퍼 고스트 악",  // S_NEED_QUEST
    "%u마리 가능",  // S_FUN_WHO_FMT
    "%u점",  // S_PTS_COST_FMT
    "체스 승리: 행운 2배!",  // S_LUCK_WON
    "체스 했어요: 보상 +1",  // S_LUCK_PLAYED
    "체스를 두면 행운이 와요",  // S_LUCK_NONE
    "누가 갈까?",  // S_WHO_GOES
    "보물 찾으러 나갔어요",  // S_AWAY
    "%u분 남음",  // S_MIN_LEFT_FMT
    "%u시간 남음",  // S_HOURS_LEFT_FMT
    "%u개 익음",  // S_RIPE_FMT
    "돌아왔어요! 받기",  // S_QUEST_BACK
    "심기",  // S_PLANT
    "물주기",  // S_WATER
    "수확",  // S_REAP
    "물 줬어요",  // S_WATERED
    "익었다!",  // S_RIPE
    "아직 시계 설정 전",  // S_TIME_UNSET
    "던지기",  // S_CAST
    "물고기를 기다려요...",  // S_WAIT_BITE
    "지금! 탭!",  // S_BITE
    "큰 걸 낚았다!",  // S_GREAT_CATCH
    "작은 물고기네",  // S_SMALL_CATCH
    "캐기",  // S_DIG
    "바위를 톡톡!",  // S_TAP_ROCK
    "출발",  // S_GO_OUT
    "1시간 후 돌아와요",  // S_BACK_IN_HOUR
    "받기",  // S_CLAIM
    "이미 누가 나가 있어요",  // S_QUEST_BUSY
    "획득",  // S_LOOT
    "힘 열매",  // S_ITEM_FRUIT_STA
    "체력 열매",  // S_ITEM_FRUIT_RES
    "속도 열매",  // S_ITEM_FRUIT_VIT
    "황금 열매",  // S_ITEM_FRUIT_GOLD
    "물고기",  // S_ITEM_FISH
    "진주",  // S_ITEM_PEARL
    "메가스톤 조각",  // S_ITEM_SHARD
    "물타입 알",  // S_ITEM_EGG_WATER
    "화석 알",  // S_ITEM_EGG_FOSSIL
    "오늘은 배불러요: 간식만",  // S_FRUIT_FULL
    "조각 10개 = 메가스톤 1개",  // S_SHARD_AUTO
    "힘 +3",  // S_FRUIT_STA_UP
    "체력 +3",  // S_FRUIT_RES_UP
    "속도 +3",  // S_FRUIT_VIT_UP
    "모두 +3, 신난다!",  // S_FRUIT_GOLD_UP
    "기뻐해요!",  // S_PEARL_HAPPY
    "냠냠, 배불러!",  // S_FISH_YUM
    "농장",  // S_HUB_FARM
    "포켓몬 %u마리",  // S_FARM_SUB_FMT
    "복원",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "특기: %s, %s",  // S_GOOD_AT_FMT
    "HP %u  공격 %u  방어 %u  속도 %u",  // S_BASE_FMT
    "힘 %u  체력 %u  속도 %u",  // S_TRAIN_FMT
    "다른 팀원으로 바꾸거나,",  // S_GYM_TIP1
    "열매로 훈련해 봐요",  // S_GYM_TIP2
    "배지",  // S_ST_BADGES
    "리그 우승",  // S_ST_CHAMP
    "놀이 수확",  // S_ST_FUN
    "%u시간",  // S_HOURS_FMT
    "%u분",  // S_MINS_FMT
    "%u점에 살까요?",  // S_BUY_FOR_FMT
    "%u점 쓸까요?",  // S_SPEND_Q_FMT
    "포인트  %ld",  // S_BOOK_FMT
    "이번 주",  // S_THIS_WEEK
    "체스 +%u (%u승)",  // S_BOOK_CHESS_FMT
    "걸음 +%u  기타 +%u",  // S_BOOK_IN_FMT
    "상점 -%u  놀이 -%u",  // S_BOOK_OUT_FMT
    "지난주: +%u  -%u",  // S_BOOK_LAST_FMT
    "포인트 대부분이 체스에서!",  // S_BOOK_CHESS_TOP
    "체스를 두면 더 벌어요",  // S_BOOK_MORE_CHESS
    "지난주",  // S_WEEK_BANNER
    "체스 +%u, 사용 %u",  // S_WEEK_SUM_FMT
    "하키",  // S_HOCKEY_BANNER
    "오늘 %u분, +%u점",  // S_HOCKEY_FMT
    "오늘 %u분 (최대 달성)",  // S_HOCKEY_MAX_FMT
    "친구",  // S_HUB_LINK
    "기기끼리 가까이 대요",  // S_HUB_LINK_HINT
    "친구를 찾는 중...",  // S_LINK_WAITING
    "아직 아무도 없어요",  // S_LINK_NOBODY
    "탭: 친구 되기",  // S_LINK_TAP
    "친구, 연결됨",  // S_LINK_FRIEND_OK
    "친구",  // S_LINK_FRIEND
    "다시 연결",  // S_LINK_REPAIR
    "너무 멀어",  // S_LINK_FAR
    "업데이트 필요",  // S_LINK_UPDATE
    "%s의 트레이너",  // S_LINK_ASK_FMT
    "친구 할까요?",  // S_LINK_ASK2
    "친구 하고 싶대요",  // S_LINK_ASKED2
    "대답을 기다려요...",  // S_LINK_WAIT_YES
    "양쪽 코드가 같나요?",  // S_LINK_CODE_HINT
    "%s, 이제 친구야!",  // S_LINK_DONE_FMT
    "안 됐어요, 다시 해봐요",  // S_LINK_FAIL
    "거절했어요",  // S_LINK_SAID_NO
    "재연결할까요?",  // S_LINK_REPAIR_Q
    "친구 목록이 꽉 찼어요",  // S_LINK_FULL
    "놀기",  // S_FR_PLAY
    "같이 깡충깡충",  // S_FR_PLAY_SUB
    "선물",  // S_FR_GIFT
    "가방에서",  // S_FR_GIFT_SUB
    "시합",  // S_FR_RACE
    "대회 종목",  // S_FR_RACE_SUB
    "체육관",  // S_FR_GYM
    "나 2 + 친구 1",  // S_FR_GYM_SUB
    "사진",  // S_FR_PHOTO
    "%u장 찍음",  // S_FR_PHOTO_SUB_FMT
    "친구 업데이트 필요",  // S_FR_OLD
    "함께 포켓몬을 탭해요!",  // S_FR_HIFIVE_HINT
    "하이파이브!",  // S_FR_HIFIVE
    "선물 고르기",  // S_FR_GIFT_PICK
    "가방이 비었어요",  // S_FR_GIFT_EMPTY
    "선물할까요?",  // S_FR_GIFT_Q
    "친구를 기다려요...",  // S_FR_GIFT_WAIT
    "%s의 선물",  // S_FR_GIFT_IN_FMT
    "%s. 받을까요?",  // S_FR_GIFT_IN2_FMT
    "선물을 보냈어요!",  // S_FR_GIFT_SENT
    "안 받았어요: 다시 가방에",  // S_FR_GIFT_BACK
    "%s 받았다!",  // S_FR_GIFT_GOT_FMT
    "%s 시합하고 싶대요",  // S_FR_RACE_IN_FMT
    "%s 체육관 가재요",  // S_FR_GYM_IN_FMT
    "%s - 갈까?",  // S_FR_GO_Q_FMT
    "친구를 기다리는 중...",  // S_FR_WAIT_FRIEND
    "친구가 바빠요",  // S_FR_BUSY
    "친구 포켓몬이 지금 못 가요",  // S_FR_CANT
    "친구가 떠났어요",  // S_FR_GONE
    "농장에서 1마리 골라요",  // S_PICK_ONE
    "함께 이겼어요!",  // S_FR_WON
    "이번엔 졌어요",  // S_FR_LOST
    "사진이 없어요",  // S_FR_NO_PHOTOS
    "달려!",  // S_FR_RUN
    "받아!",  // S_FR_CATCH
    "춤추자!",  // S_FR_DANCE
    "만나기",  // S_LINK_TITLE
    "만나기와 편지",  // S_HUB_FRIENDS_SUB
    "방문, 엽서, 선물",  // S_ML_READY
    "먼저 한 번 만나요",  // S_ML_NEED_MEET
    "친구가 없어요",  // S_ML_NO_FRIENDS
    "지금 동기화",  // S_ML_SYNC
    "곧 동기화해요",  // S_ML_SYNCING
    "놀러가기",  // S_ML_VISIT
    "파트너를 보내요",  // S_ML_VISIT_SUB
    "엽서",  // S_ML_CARD
    "배달부가 전해줘요",  // S_ML_CARD_SUB
    "선물",  // S_ML_GIFT
    "%u개 가는 중",  // S_ML_ONWAY_FMT
    "배달부 고르기",  // S_ML_PICK_MSGR
    "뭐라고 쓸까?",  // S_ML_PICK_PHRASE
    "그림 고르기",  // S_ML_PICK_STICKER
    "배달부: %s",  // S_ML_CARRIES_FMT
    "보낼까요?",  // S_ML_SEND_Q
    "%s에게 갈까?",  // S_ML_VISIT_Q_FMT
    "보냈어요! 다음 동기화 때 도착",  // S_ML_SENT
    "편지가 많아요, 잠깐 기다려요",  // S_ML_FULL
    "오늘 방문은 충분해요",  // S_ML_LIMIT
    "%s의 엽서:",  // S_ML_FROM_CARD_FMT
    "%s의 선물:",  // S_ML_FROM_GIFT_FMT
    "%s의 %s 놀러 왔어요!",  // S_ML_VISITED_FMT
    "선물이 가방으로 돌아왔어요",  // S_ML_BACK
    "탭해서 열기",  // S_ML_TAP
    "안녕!",  // S_PH_HELLO
    "보고 싶어!",  // S_PH_MISS
    "같이 놀자!",  // S_PH_PLAY
    "내일 만나!",  // S_PH_TOMORROW
    "좋은 아침!",  // S_PH_MORNING
    "좋은 꿈 꿔!",  // S_PH_DREAMS
    "고마워!",  // S_PH_THANKS
    "넌 할 수 있어!",  // S_PH_CHEER
    "생일 축하해!",  // S_PH_BIRTHDAY
    "최고의 하루였어!",  // S_PH_HAPPY
    "오늘 체스 이겼어!",  // S_PH_CHESS
    "내 포켓몬이 진화했어!",  // S_PH_EVOLVED
    "백업",  // S_BACKUP
    "지금 저장",  // S_BK_SAVE
    "새 백업을 저장할까요?",  // S_BK_SAVE_Q
    "백업 완료",  // S_BK_SAVED
    "백업 실패",  // S_BK_FAIL
    "보상",  // S_REWARD_BANNER
    "+%u점 (오늘 %u점)",  // S_REWARD_FMT
    "하키 +%u  보상 +%u",  // S_BOOK_EXTRA_FMT
    "자는 중엔 진화 못 해요",  // S_EVO_ASLEEP
    "다음 진화형이 농장에 있어요",  // S_EVO_FARM
    "도시 변경됨",  // S_PLACE_OK
    "도시를 못 찾음",  // S_PLACE_BAD
    "체력 물약",  // S_ITEM_POTION_END
    "크게",  // S_VOL_HIGH
    "보통",  // S_VOL_MED
    "작게",  // S_VOL_LOW
    "%u시간 %u분 후 Lv.%u",  // S_NEXT_LVL_H_FMT
    "먼저 WI-FI를 설정해요",  // S_ML_NO_WIFI
    "포켓몬 10마리 등록하기:",  // S_UNLOCK_EASY_HINT
    "민트",  // S_ITEM_MINT
    "농장에 이미 한 마리 있어요",  // S_FARM_HAS_ONE
    "교환",  // S_FR_TRADE
    "농장 포켓몬 교환",  // S_FR_TRADE_SUB
    "%s 님이 교환하고 싶대요",  // S_FR_TRADE_IN_FMT
    "교환!",  // S_FR_TRADE_GO
    "%s 받았어요!",  // S_FR_TRADE_GOT_FMT
    "이번엔 교환 안 했어요",  // S_FR_TRADE_NO
    "%s 님은 이미 있어요",  // S_FR_TRADE_HAS_FMT
    "다른 포켓몬을 골라요",  // S_FR_TRADE_SAME
    "이로치 사탕",  // S_ITEM_SHINY_CANDY
    "%s 이로치가 됐어요!",  // S_SHINY_NOW_FMT
    "이로치 모습이 없어요",  // S_NO_SHINY_ART
    "집에 초대",  // S_G_INVITE
    "초대할 수 있어요",  // S_G_READY
    "%s 답장은 %u시까지",  // S_G_WAIT_FMT
    "%s 답장 기다리는 중",  // S_G_LATE_FMT
    "%s 놀러 왔어요",  // S_G_STAYING_FMT
    "%s 다음에 온대요",  // S_G_DECLINED_FMT
    "%u시간 후에 다시",  // S_G_AGAIN_FMT
    "%s 가는 중",  // S_G_TRAVEL_FMT
    "%s %u시간 남음",  // S_G_AT_FMT
    "%s, %s네 집에 있어요",  // S_G_AWAY_FMT
    "하루 종일",  // S_G_STAY
    "하룻밤 자기",  // S_G_NIGHT
    "함께 일하기",  // S_G_WORK
    "오늘 %u시에 귀가",  // S_G_TODAY_FMT
    "내일 %u시에 귀가",  // S_G_TOMORROW_FMT
    "모레 %u시에 귀가",  // S_G_LATER_FMT
    "%u시부터",  // S_G_FROM_FMT
    "%s 초대할까요?",  // S_G_ASK_FMT
    "%s의 초대가 왔어요!",  // S_G_INVITED_FMT
    "고르기",  // S_G_PICK
    "다음에",  // S_G_NEXT_TIME
    "%s, %s네 집으로?",  // S_G_GO_FMT
    "새 파트너 고르기",  // S_G_NEW_COMP
    "농장 친구가 필요해요",  // S_G_NEED_COMP
    "%s의 %s 놀러 왔어요!",  // S_GS_WELCOME
    "또 봐!",  // S_GS_BYE
    "같이 놀 친구를 기다려요",  // S_GS_WAIT
    "다녀왔어!",  // S_GS_BACK
    "%u골 넣었어!",  // S_GS_GOALS
    "작은 침대 옆에 등이 켜졌어",  // S_GS_BEDS
    "벽돌 %u개 쌓았어!",  // S_GS_BRICKS
    "팀 선물: %s",  // S_COOP_GIFT_FMT
    "오늘 팀 선물은 끝났어요",  // S_COOP_GIFT_DONE
    "여기는 이미 이겼어요",  // S_COOP_HAD
    "풍경",  // S_VIEW_SCENE
    "마당",  // S_VIEW_YARD
    "아직 서먹",  // S_REL_STRANGER
    "아는 사이",  // S_REL_KNOWN
    "좋은 친구",  // S_REL_FRIEND
    "단짝",  // S_REL_CLOSE
    "여기에 놓기",  // S_NEST_PUT
    "%u일 남음",  // S_NEST_DAYS_FMT
    "다 됐어요! 알을 터치하세요",  // S_NEST_READY
    "벌써 알이 3개 있어요",  // S_NEST_FULL
    "새 지방을 열면 쓸 수 있어요",  // S_NEST_LOCKED
    "알을 찾았어요!",  // S_NEST_FOUND
    "하루 덜 기다려요",  // S_NEST_POTION
    "오늘은 이미 썼어요",  // S_NEST_TODAY
    "터치!",  // S_NEST_TAP
    "마당에 알이 없어요",  // S_NEST_NONE
    "알을 골라요",  // S_NEST_WHICH
    "깨울까요?",  // S_NEST_WAKE
    "마지막에 연 아이가 남아요",  // S_NEST_LAST
    "이 알을 열까요?",  // S_NEST_OPEN
    "새 친구 없음",  // S_NEST_NONEW
    "알 3개를 드려요!",  // S_NEST_GIFT
    "가방에 넣었어요",  // S_NEST_BAG
    "기다리는 알",  // S_NEST_ROW
    "새로 등록!",  // S_HATCH_NEW
    "보통",  // S_RAR_COMMON
    "희귀",  // S_RAR_RARE
    "전설",  // S_RAR_LEGEND
    "아기는 농장에서 살아요",  // S_HATCH_FARM
    "농장에 이미 있어요: %s",  // S_HATCH_WHY_FMT
    "집에 갈까요?",  // S_TRIP_HOME_Q
    "하루 동안 걸어가요",  // S_TRIP_DAY
    "내일 아침 7시에 도착해요",  // S_TRIP_TMRW
    "오늘 아침 7시에 도착해요",  // S_TRIP_TODAY
    "집으로",  // S_TRIP_HOME
    "더 놀기",  // S_TRIP_STAY
    "집으로 가는 중",  // S_TRIP_GOING
    "계속 여행하기",  // S_TRIP_KEEP
    "여행을 떠날까요?",  // S_TRIP_GO_Q
    "매일 아침 새로운 곳으로",  // S_TRIP_GO_HINT
    "아직 여행 지도가 없어요",  // S_TRIP_NO_MAPS
    "지도를 새로 받아야 해요",  // S_TRIP_OLD_MAPS
    "도착했어요!",  // S_TRIP_HERE
    "집에 도착했어요!",  // S_TRIP_BACK
    "맑음",  // S_SKY_CLEAR
    "흐림",  // S_SKY_CLOUDY
    "안개",  // S_SKY_FOG
    "비",  // S_SKY_RAIN
    "눈",  // S_SKY_SNOW
    "천둥 번개",  // S_SKY_STORM
    "낮",  // S_SKY_DAY
    "저녁",  // S_SKY_DUSK
    "밤",  // S_SKY_NIGHT
    "아침",  // S_SKY_DAWN
    "새 스탬프!",  // S_STAMP_NEW
    "이미 스탬프가 있어요",  // S_STAMP_HAD
    "지도집",  // S_HUB_MAPBOOK
    "스탬프 %u",  // S_STAMPS_TOTAL_FMT
    "스탬프 %u/%u",  // S_MAP_STAMPS_FMT
    "아직 안 열림",  // S_MAP_LOCKED
    "엽서가 없어요",  // S_MAP_NO_CARDS
    "탭: 엽서",  // S_MAP_HINT
    "히스이",  // S_MAP_ZONE5
    "알이 깨어나면 풍경이 보여요",  // S_VIEW_EGGS
    "집에 도착하면 풍경이 보여요",  // S_VIEW_TRIP
    "SD 카드를 확인해 주세요",  // S_TRIP_CHECK_SD
    "SD 카드를 넣고 다시 켜 주세요",  // S_TRIP_RESTART
    "여행 지도 %d/%d",  // S_TRIP_PACKS
    "%s 없음",  // S_TRIP_MISSING
    "%s 업데이트 필요",  // S_TRIP_UPDATE
    "다 썼어요",  // S_NONE
    "오늘은 배불러요",  // S_FRUIT_FULL_FARM
    "음성",  // S_VZ_TITLE
    "누르고 말해요",  // S_VZ_HOLD
    "놓으면 끝나요",  // S_VZ_REC
    "더 길게 눌러요",  // S_VZ_SHORT
    "눌러서 들어요",  // S_VZ_TAP
    "다시 녹음",  // S_VZ_AGAIN
    "보내기",  // S_VZ_SEND
    "지난 음성 듣기",  // S_VZ_LAST
    "소리를 켜 주세요",  // S_VZ_MUTE
    "녹음이 안 돼요",  // S_VZ_NOMIC
    "%s의 음성",  // S_VZ_FROM_FMT
    "나: %s",  // S_ME_FMT
    "내 이름:",  // S_MY_NAME
    "친구 이름:",  // S_NICK
    "저장! 친구에게 보여요",  // S_NAME_SAVED
    "저장하지 못했어요",  // S_NAME_FAIL
    "놀이 시간",  // S_PT_TITLE
    "부모 코드를 정해요",  // S_PT_CHOOSE
    "한 번 더 입력",  // S_PT_AGAIN
    "부모 코드",  // S_PT_CODE
    "코드가 달라요",  // S_PT_MISMATCH
    "코드가 아니에요",  // S_PT_WRONG
    "1분만 기다려요",  // S_PT_WAIT
    "다른 코드를 정해요",  // S_PT_OTHER
    "놀이",  // S_PT_PLAY
    "휴식",  // S_PT_REST
    "바로 휴식",  // S_PT_NOW
    "시작",  // S_PT_START
    "중지",  // S_PT_STOP
    "코드 바꾸기",  // S_PT_CHG
    "타이머 시작",  // S_PT_STARTED
    "타이머 끝",  // S_PT_STOPPED
    "코드 저장됨",  // S_PT_CODE_OK
    "5분 남았어요",  // S_PT_WARN5
    "1분 남았어요",  // S_PT_WARN1
    "휴식 시간",  // S_PT_REST_TITLE
    "%u분 뒤 다시",  // S_PT_BACK_M_FMT
    "%u시간 %u분 뒤",  // S_PT_BACK_HM_FMT
    "%u시간 뒤 다시",  // S_PT_BACK_H_FMT
    "이제 놀아요!",  // S_PT_DONE
    "%u시간 %u분",  // S_PT_HM_FMT
  },
  // ---------------- RU ----------------
  // Ruso en UTF-8 con la fuente cirilica 5x8 (i18n.h). Solo ASCII y cirilico basico:
  // sin comillas angulares, rayas largas ni el signo de numero, que la fuente no trae.
  // Los numeros van con "dos puntos" (Побед: %u) para no tener que declinar.
  {
    "Эволюционирует!",  // S_EVOLVING
    "Ням-ням!",  // S_EATING
    "Ему нравится!",  // S_LIKES
    "Хочет есть!",  // S_HUNGRY
    "Пора купаться!",  // S_NEEDS_BATH
    "Совсем устал...",  // S_EXHAUSTED
    "Грустит...",  // S_SAD
    "Пухленький...",  // S_CHUBBY
    "Это ШАЙНИ!!",  // S_IS_SHINY
    "Он счастлив",  // S_HAPPY
    "СПАСИБО! Увидимся на ферме",  // S_FAREWELL
    "Он сбежал...",  // S_RUNAWAY
    "Пока! Машет на прощание...",  // S_GOODBYE
    "ЯЙЦО",  // S_EGG_HDR
    "Легендарное яйцо!?",  // S_EGG_LEGEND
    "Редкое яйцо!",  // S_EGG_RARE
    "Коснись яйца...",  // S_EGG_TOUCH
    "Шевелится!",  // S_EGG_MOVES
    "Почти готово!",  // S_EGG_ALMOST
    "ПОКЕДЕКС %u/1025",  // S_POKEDEX_FMT
    "%s%s Ур.%u",  // S_NAME_FMT
    "Отпустить %s?",  // S_RELEASE_FMT
    "ДА",  // S_YES
    "НЕТ",  // S_NO
    "НАСТРОЙКИ",  // S_SET_TIME
    "свайп вверх: назад",  // S_CLOCK_CANCEL
    "Язык",  // S_LANG_LABEL
    "МЕДАЛЬ!",  // S_MEDAL_BANNER
    "ОТЛИЧНО!",  // S_GREAT
    "ДНЕЙ ПОДРЯД: %u!",  // S_STREAK_DAYS_FMT
    "ПОДРЯД %u  рекорд %u",  // S_STREAK_FMT
    "ДРУЖБА",  // S_VIN
    "ВОЗРАСТ %lu дн.",  // S_INFO_FMT
    "нажми на имя: переименовать",  // S_RENAME_HINT
    "СПОСОБНОСТИ",  // S_BATTLE
    "СИЛ",  // S_STAT_ATK
    "ВЫН",  // S_STAT_DEF
    "СКР",  // S_STAT_SPE
    "ВЕС",  // S_STAT_WGT
    "МЕДАЛИ %d/%d",  // S_MEDALS_FMT
    "нажми: назад",  // S_BACK
    "ИМЯ:",  // S_NAME
    "нажми: назад",  // S_DETAIL_BACK
    "ЕДА",  // S_BAR_FOOD
    "РАД",  // S_BAR_JOY
    "ЭНЕ",  // S_BAR_ENE
    "ЧИС",  // S_BAR_HYG
    "ПРОГРЕСС",  // S_PROGRESS
    "Ур.%u",  // S_LVL_FMT
    "%u мин до Ур.%u",  // S_NEXT_LVL_FMT
    "ЭВОЛЮЦИЯ",  // S_EVO_LABEL
    "Конечная форма",  // S_FINAL_FORM
    "Готов к эволюции!",  // S_EVO_READY
    "Для эволюции все >=40",  // S_EVO_BLOCKED
    "Эволюция через %uд %uч",  // S_EVO_IN_FMT
    "Промахи: %u",  // S_MISTAKES_FMT
    "ЗВУК ДА",  // S_SND_ON
    "ЗВУК НЕТ",  // S_SND_OFF
    "ЭВОЛЮЦИЯ!",  // S_EVO_TAP
    "%s хочет на покой",  // S_FAREWELL_BTN
    "%s скучает без тебя...",  // S_RUNAWAY_BTN
    "Эволюция?",  // S_EVO_Q
    "Оставить так",  // S_EVO_KEEP
    "Отправить на ферму?",  // S_FAR_Q
    "На ферму",  // S_FAR_GO
    "Остаться вместе",  // S_FAR_STAY
    "Выбери первого покемона",  // S_CHOOSE_STARTER
    "Нет спрайтов",  // S_NO_SPRITES
    "Запиши их на SD-карту",  // S_LOAD_SPRITES
    "Заболел...",  // S_SICK
    "Забрать",  // S_COLLECT
    "Отпустить",  // S_RELEASE
    "ФЕРМА %u",  // S_FARM_FMT
    "Ферма пуста",  // S_FARM_EMPTY
    "Сменить",  // S_SWAP
    "Сначала выведи яйцо",  // S_HATCH_FIRST
    "На ферму!",  // S_TO_FARM
    "Нужна SD-карта",  // S_NEED_SD
    "КАНТО",  // S_REGION_1
    "ДЖОТО",  // S_REGION_2
    "ХОЭНН",  // S_REGION_3
    "СИННО",  // S_REGION_4
    "ЮНОВА",  // S_REGION_5
    "КАЛОС",  // S_REGION_6
    "АЛОЛА",  // S_REGION_7
    "ГАЛАР",  // S_REGION_8
    "ПАЛЬДЕЯ",  // S_REGION_9
    "МАГАЗИН  %ld",  // S_SHOP_FMT
    "СУМКА",  // S_BAG
    "КОНФЕТА",  // S_ITEM_CANDY
    "ЛЕКАРСТВО",  // S_ITEM_MEDICINE
    "ЗЕЛЬЕ СИЛЫ",  // S_ITEM_POTION_STR
    "ЗЕЛЬЕ СКОР.",  // S_ITEM_POTION_SPD
    "АМУЛЕТ",  // S_ITEM_SHINY_CHARM
    "ЯЙЦО",  // S_ITEM_EGG_COMMON
    "РЕДКОЕ ЯЙЦО",  // S_ITEM_EGG_RARE
    "ЛЕГЕНД. ЯЙЦО",  // S_ITEM_EGG_LEGEND
    "Куплено!",  // S_BOUGHT
    "Не хватает очков",  // S_NO_POINTS
    "Нет, купи в магазине",  // S_NONE_LEFT
    "Готово!",  // S_USED
    "Уже максимум",  // S_MAXED
    "Не болеет",  // S_NOT_SICK
    "Для следующего яйца",  // S_CHARM_AUTO
    "Нет напарника",  // S_NO_PARTNER
    "Выбери яйцо",  // S_PICK_EGG
    "МАГАЗИН",  // S_GO_SHOP
    "Партий: %u, побед: %u",  // S_REPORT_FMT
    "очки: +%ld",  // S_REPORT_PTS_FMT
    "Новый рекорд!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Телефон: сеть TamaPoke",  // S_WIFI_HINT1
    "открой 192.168.4.1",  // S_WIFI_HINT2
    "Wi-Fi сохранён",  // S_WIFI_SAVED
    "Загружаю шахматы...",  // S_SYNCING
    "Ошибка синхр.",  // S_SYNC_FAIL
    "С Новым годом!",  // S_HOL_NEWYEAR
    "С Лунным Новым годом!",  // S_HOL_CNY
    "Праздник фонарей!",  // S_HOL_LANTERN
    "С Днём святого Валентина!",  // S_HOL_VALENTINE
    "С Пасхой!",  // S_HOL_EASTER
    "С Днём матери!",  // S_HOL_MOTHER
    "Праздник драконьих лодок!",  // S_HOL_DRAGONBOAT
    "С Днём отца!",  // S_HOL_FATHER
    "С Днём Канады!",  // S_HOL_CANADA
    "Праздник середины осени!",  // S_HOL_MIDAUTUMN
    "С Днём благодарения!",  // S_HOL_THANKSGIVING
    "С Хэллоуином!",  // S_HOL_HALLOWEEN
    "С Рождеством!",  // S_HOL_CHRISTMAS
    "С днём рождения, %s!",  // S_HOL_BIRTHDAY
    "%s: ДЕКС ГОТОВ!",  // S_REGION_DONE_FMT
    "очки +%d  Шайни-яйцо!",  // S_REGION_REWARD_FMT
    "ШАЙНИ ЛЕГЕНДА",  // S_ITEM_EGG_REGION
    "Обожает дождь!",  // S_WX_LIKE_RAIN
    "Не любит дождь...",  // S_WX_HATE_RAIN
    "Снег! Ура!",  // S_WX_LIKE_SNOW
    "Брр... холодно",  // S_WX_COLD
    "Какое солнышко!",  // S_WX_LIKE_SUN
    "ШАГИ СЕГОДНЯ %lu",  // S_STEPS_FMT
    "АЛЬБОМ",  // S_ALBUM
    "АЛЬБОМ %d",  // S_ALBUM_FMT
    "Пока нет воспоминаний",  // S_ALBUM_EMPTY
    "Ушёл на покой на ферму",  // S_END_FAREWELL
    "Сбежал",  // S_END_RUNAWAY
    "Отпущен",  // S_END_RELEASE
    "На ферму",  // S_END_FARM
    "Спокойный",  // S_NAT_EASY
    "Обжора",  // S_NAT_GLUTTON
    "Игривый",  // S_NAT_PLAYFUL
    "Чистюля",  // S_NAT_TIDY
    "Лентяй",  // S_NAT_LAZY
    "Доброе утро!",  // S_SAY_MORNING
    "Хочется спать...",  // S_SAY_NIGHT
    "Хочу ягодку...",  // S_SAY_HUNGRY
    "Пора купаться?",  // S_SAY_DIRTY
    "Поиграй со мной!",  // S_SAY_BORED
    "Так устал...",  // S_SAY_TIRED
    "Побед в шахматах: %u!",  // S_SAY_CHESS_WIN_FMT
    "Вчера хорошо сыграли!",  // S_SAY_CHESS_PLAYED
    "Люблю тебя, %s!",  // S_SAY_LOVE
    "Привет!",  // S_SAY_HI
    "Животик урчит...",  // S_SAY_GLUTTON
    "Давай играть!",  // S_SAY_PLAYFUL
    "Люблю быть чистым",  // S_SAY_TIDY
    "Ещё пять минуточек",  // S_SAY_LAZY
    "Какой хороший день",  // S_SAY_EASY
    "Бантик",  // S_ACC_BOW
    "Цветок",  // S_ACC_FLOWER
    "Кепка",  // S_ACC_CAP
    "Шляпа ведьмы",  // S_ACC_WITCH
    "Цилиндр",  // S_ACC_TOPHAT
    "Корона",  // S_ACC_CROWN
    "АКСЕССУАРЫ",  // S_ACCESSORIES
    "ЕСТЬ",  // S_OWNED
    "НАДЕТО",  // S_WEARING
    "Надето!",  // S_PUT_ON
    "Снято",  // S_TAKE_OFF
    "%s пришёл в гости!",  // S_VISIT_FMT
    "Копии пока нет",  // S_NO_BACKUP
    "Восстановить эту копию?",  // S_RESTORE_Q
    "Восстанавливаю...",  // S_RESTORING
    "Как приятно~",  // S_SAY_STROKE
    "УРОЖАЙ ФЕРМЫ!",  // S_HARVEST
    "очки +%u",  // S_HARVEST_PTS_FMT
    "Хи-хи~",  // S_SAY_HEAD
    "Хи-хи-хи!",  // S_SAY_BELLY
    "Ха-ха, щекотно!",  // S_SAY_TICKLE
    "Эй, хватит!",  // S_SAY_ANNOYED
    "Уиии!",  // S_SAY_SPIN
    "Вкусно!",  // S_SAY_YUM
    "Весело!",  // S_SAY_FUN
    "*потягушки*",  // S_SAY_STRETCH
    "Выпил лекарство сам!",  // S_SAY_SELFMED
    "ЗЕЛЬЕ ДЛЯ ЯИЦ",  // S_ITEM_POTION_HATCH
    "Сейчас не нужно",  // S_CANT_USE
    "ЗАКРЫТО",  // S_REGION_LOCKED
    "Собери всех покемонов из яиц",  // S_UNLOCK_HINT
    "НОВЫЙ РЕГИОН!",  // S_REGION_UNLOCK
    "устаёт на %u%% меньше",  // S_FX_STA_FMT
    "грустит на %u%% меньше",  // S_FX_VIT_FMT
    "болеет на %u%% реже",  // S_FX_RES_FMT
    "%u.%u",  // S_DATE_FMT
    "ВС",  // S_WD_0
    "ПН",  // S_WD_1
    "ВТ",  // S_WD_2
    "СР",  // S_WD_3
    "ЧТ",  // S_WD_4
    "ПТ",  // S_WD_5
    "СБ",  // S_WD_6
    "ИТОГИ",  // S_STATS
    "Вырастил",  // S_ST_RAISED
    "Покедекс",  // S_ST_DEX
    "Шайни",  // S_ST_SHINY
    "Открыто регионов",  // S_ST_UNLOCKED
    "Собрано регионов",  // S_ST_DONE
    "Лучшая серия",  // S_ST_STREAK
    "Медали",  // S_ST_MEDALS
    "Шаги",  // S_ST_STEPS
    "Очки за шахматы",  // S_ST_CHESS
    "Ферма",  // S_ST_FARM
    "нажми: открыть",  // S_TAP_OPEN
    "ОБНОВИТЬ",  // S_SYNC_NOW
    "Новых партий нет",  // S_SYNC_NONE
    "и имя на chess.com",  // S_WIFI_HINT3
    "Укажи имя chess.com в WI-FI",  // S_NEED_CHESS
    "10 000 шагов! +10 очков",  // S_SAY_STEP_BONUS
    "ЗАНЯТИЯ",  // S_HUB_TITLE
    "ТУРНИР",  // S_HUB_SPORTS
    "Выиграй Мега-камень",  // S_HUB_SPORTS_HINT
    "Спит...",  // S_ASLEEP
    "свайп вправо: назад",  // S_SWIPE_R_BACK
    "МЕГА-КАМЕНЬ",  // S_ITEM_MEGA_STONE
    "МЕГА %s%s",  // S_MEGA_NAME_FMT
    "Нет Мега-формы",  // S_MEGA_NO_FORM
    "Уже Мега",  // S_MEGA_ALREADY
    "МЕГА-ЭВОЛЮЦИЯ!",  // S_SAY_MEGA
    "Снова обычный",  // S_SAY_MEGA_END
    "БЕГ 100 М",  // S_EV_SPRINT
    "БАРЬЕРЫ",  // S_EV_HURDLES
    "ПЛАВАНИЕ",  // S_EV_SWIM
    "В ДЛИНУ",  // S_EV_LONGJUMP
    "В ВЫСОТУ",  // S_EV_HIGHJUMP
    "Важна скорость",  // S_HOW_SPRINT
    "Скорость и прыгучесть",  // S_HOW_HURDLES
    "Скорость и выносливость",  // S_HOW_SWIM
    "Сила и скорость",  // S_HOW_LONGJUMP
    "Важна сила",  // S_HOW_HIGHJUMP
    "нажми: старт",  // S_TAP_START
    "СТАРТ!",  // S_GO
    "ЗОЛОТО",  // S_GOLD
    "СЕРЕБРО",  // S_SILVER
    "БРОНЗА",  // S_BRONZE
    "Получен Мега-камень!",  // S_GOT_STONE
    "Камень дня уже получен",  // S_STONE_TODAY
    "%u.%u с",  // S_SECS_FMT
    "%u.%02u м",  // S_METERS_FMT
    "против %s и %s",  // S_VS_FMT
    "Слишком устал",  // S_TOO_TIRED
    "ТЫ",  // S_YOU
    "Бонус: Электро, Борьба",  // S_BONUS_SPRINT
    "Бонус: Борьба, Жук",  // S_BONUS_HURDLES
    "Бонус: Вода, Лёд",  // S_BONUS_SWIM
    "Бонус: Борьба, Полёт",  // S_BONUS_LONGJUMP
    "Бонус: Полёт, Психо",  // S_BONUS_HIGHJUMP
    "Ты +%u%%",  // S_BONUS_UP_FMT
    "Ты -%u%%",  // S_BONUS_DOWN_FMT
    "В траве: ",  // S_GRASS_FOUND
    "Код шагов телефона",  // S_ST_PHONE
    "ШТАНГА",  // S_EV_LIFT
    "ЛАЗАНИЕ",  // S_EV_CLIMB
    "НЫРЯНИЕ",  // S_EV_DIVE
    "КОНЬКИ",  // S_EV_SKATE
    "ФАКЕЛ",  // S_EV_TORCH
    "КРОСС",  // S_EV_TRAIL
    "Важна сила",  // S_HOW_LIFT
    "Сила и скорость",  // S_HOW_CLIMB
    "Важна техника",  // S_HOW_DIVE
    "Важна скорость",  // S_HOW_SKATE
    "Важна выносливость",  // S_HOW_TORCH
    "Всего понемногу",  // S_HOW_TRAIL
    "Бонус: Борьба, Сталь, Камень",  // S_BONUS_LIFT
    "Бонус: Камень, Земля, Жук",  // S_BONUS_CLIMB
    "Бонус: Вода, Психо, Полёт",  // S_BONUS_DIVE
    "Бонус: Лёд, Фея",  // S_BONUS_SKATE
    "Бонус: Огонь, Дракон",  // S_BONUS_TORCH
    "Бонус: Тьма, Призрак, Яд",  // S_BONUS_TRAIL
    "%u кг",  // S_KG_FMT
    "%u.%u очк.",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "АРЕНЫ",  // S_GYMS
    "АРЕНЫ %s",  // S_GYMS_TITLE_FMT
    "Значки %u/8",  // S_BADGES_FMT
    "ЛИГА",  // S_LEAGUE
    "ЧЕМПИОН",  // S_CHAMPION
    "свайп: регионы",  // S_GYMS_HINT
    "Сначала собери 8 значков",  // S_LEAGUE_LOCKED
    "Сегодня уже пробовали",  // S_GYM_TRIED
    "Сначала прошлый значок",  // S_GYM_NEED_BADGE
    "Нужно 2 на ферме",  // S_NEED_FARM2
    "Элита четырёх",  // S_ELITE
    "Чемпион",  // S_CHAMP_ROLE
    "ВЫЗОВ",  // S_CHALLENGE
    "РЕВАНШ",  // S_REMATCH
    "ВЫБЕРИ 2",  // S_PICK_TWO
    "ДАЛЕЕ",  // S_NEXT
    "СОСТАВ",  // S_LINEUP
    "Нажми своего для замены",  // S_LINEUP_HINT
    "СТАРТ",  // S_START
    "%s  Раунд %u/3",  // S_ROUND_FMT
    "Победа!",  // S_ROUND_WON
    "Поражение",  // S_ROUND_LOST
    "нажми: дальше",  // S_TAP_NEXT
    "Получен %s!",  // S_GOT_BADGE_FMT
    "Ещё: %s",  // S_ALSO_GOT_FMT
    "Проигрыш. Попробуй завтра",  // S_GYM_LOST
    "ЧЕМПИОН!",  // S_LEAGUE_WON
    "Лига окончена. Завтра снова",  // S_LEAGUE_LOST
    "Обычный",  // S_TY_NORMAL
    "Огонь",  // S_TY_FIRE
    "Вода",  // S_TY_WATER
    "Трава",  // S_TY_GRASS
    "Электро",  // S_TY_ELECTRIC
    "Лёд",  // S_TY_ICE
    "Борьба",  // S_TY_FIGHTING
    "Яд",  // S_TY_POISON
    "Земля",  // S_TY_GROUND
    "Полёт",  // S_TY_FLYING
    "Психо",  // S_TY_PSYCHIC
    "Жук",  // S_TY_BUG
    "Камень",  // S_TY_ROCK
    "Призрак",  // S_TY_GHOST
    "Дракон",  // S_TY_DRAGON
    "Тьма",  // S_TY_DARK
    "Сталь",  // S_TY_STEEL
    "Фея",  // S_TY_FAIRY
    "Значков: %u",  // S_BADGES_TOTAL_FMT
    "ИГРЫ",  // S_HUB_FUN
    "Рыбалка, сад, раскопки...",  // S_HUB_FUN_HINT
    "ИГРЫ  %ld",  // S_FUN_TITLE_FMT
    "САД",  // S_FUN_GARDEN
    "РЫБАЛКА",  // S_FUN_FISH
    "ШАХТА",  // S_FUN_MINE
    "СОКРОВИЩА",  // S_FUN_QUEST
    "Трава Жук Земля Яд Фея",  // S_NEED_GARDEN
    "Нужны: Вода Лёд Дракон",  // S_NEED_FISH
    "Нужны: Камень Сталь Борьба Огонь",  // S_NEED_MINE
    "Обычный Полёт Электро Психо Призрак Тьма",  // S_NEED_QUEST
    "Могут идти: %u",  // S_FUN_WHO_FMT
    "%u очк.",  // S_PTS_COST_FMT
    "Победа в шахматах: удача x2!",  // S_LUCK_WON
    "Шахматы: +1 находка",  // S_LUCK_PLAYED
    "Сыграй в шахматы на удачу",  // S_LUCK_NONE
    "КТО ИДЁТ?",  // S_WHO_GOES
    "Ищет сокровища",  // S_AWAY
    "Ещё %u мин",  // S_MIN_LEFT_FMT
    "Ещё %u ч",  // S_HOURS_LEFT_FMT
    "Готово: %u",  // S_RIPE_FMT
    "Вернулся! Забери",  // S_QUEST_BACK
    "ПОСАДИТЬ",  // S_PLANT
    "ПОЛИТЬ",  // S_WATER
    "СОБРАТЬ",  // S_REAP
    "Полито",  // S_WATERED
    "Созрело!",  // S_RIPE
    "Время ещё не задано",  // S_TIME_UNSET
    "ЗАБРОС",  // S_CAST
    "Ждём поклёвку...",  // S_WAIT_BITE
    "Клюёт! Жми!",  // S_BITE
    "Отличный улов!",  // S_GREAT_CATCH
    "Только маленькая",  // S_SMALL_CATCH
    "КОПАТЬ",  // S_DIG
    "Стучи по камню!",  // S_TAP_ROCK
    "В ПУТЬ",  // S_GO_OUT
    "Вернётся через час",  // S_BACK_IN_HOUR
    "ЗАБРАТЬ",  // S_CLAIM
    "Кто-то уже в пути",  // S_QUEST_BUSY
    "Найдено",  // S_LOOT
    "ПЛОД СИЛЫ",  // S_ITEM_FRUIT_STA
    "ПЛОД ВЫНОСЛ.",  // S_ITEM_FRUIT_RES
    "ПЛОД СКОР.",  // S_ITEM_FRUIT_VIT
    "ЗОЛОТОЙ ПЛОД",  // S_ITEM_FRUIT_GOLD
    "РЫБА",  // S_ITEM_FISH
    "ЖЕМЧУГ",  // S_ITEM_PEARL
    "МЕГА-ОСКОЛОК",  // S_ITEM_SHARD
    "ВОДНОЕ ЯЙЦО",  // S_ITEM_EGG_WATER
    "ДРЕВНЕЕ ЯЙЦО",  // S_ITEM_EGG_FOSSIL
    "Сегодня уже сыт: просто перекус",  // S_FRUIT_FULL
    "10 осколков = 1 Мега-камень",  // S_SHARD_AUTO
    "СИЛ +3",  // S_FRUIT_STA_UP
    "ВЫН +3",  // S_FRUIT_RES_UP
    "СКР +3",  // S_FRUIT_VIT_UP
    "Всё +3, ура!",  // S_FRUIT_GOLD_UP
    "Как здорово!",  // S_PEARL_HAPPY
    "Вкусно, наелся!",  // S_FISH_YUM
    "ФЕРМА",  // S_HUB_FARM
    "Всего: %u",  // S_FARM_SUB_FMT
    "ВОССТАНОВИТЬ",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Хорош в: %s, %s",  // S_GOOD_AT_FMT
    "ОЗ %u  АТК %u  ЗАЩ %u  СКР %u",  // S_BASE_FMT
    "СИЛ %u  ВЫН %u  СКР %u",  // S_TRAIN_FMT
    "Попробуй других напарников,",  // S_GYM_TIP1
    "или тренируйся с плодами",  // S_GYM_TIP2
    "Значки",  // S_ST_BADGES
    "Титулы лиги",  // S_ST_CHAMP
    "Находки",  // S_ST_FUN
    "%u ч",  // S_HOURS_FMT
    "%u мин",  // S_MINS_FMT
    "Купить за %u очк.?",  // S_BUY_FOR_FMT
    "Потратить %u очк.?",  // S_SPEND_Q_FMT
    "ОЧКИ  %ld",  // S_BOOK_FMT
    "Эта неделя",  // S_THIS_WEEK
    "Шахматы +%u (побед %u)",  // S_BOOK_CHESS_FMT
    "Шаги +%u  Другое +%u",  // S_BOOK_IN_FMT
    "Магазин -%u  Игры -%u",  // S_BOOK_OUT_FMT
    "Прошлая неделя: +%u  -%u",  // S_BOOK_LAST_FMT
    "Больше всего очков за шахматы!",  // S_BOOK_CHESS_TOP
    "Играй в шахматы - будет больше",  // S_BOOK_MORE_CHESS
    "ПРОШЛАЯ НЕДЕЛЯ",  // S_WEEK_BANNER
    "Шахматы +%u, потрачено %u",  // S_WEEK_SUM_FMT
    "ХОККЕЙ",  // S_HOCKEY_BANNER
    "Сегодня %u мин, очки +%u",  // S_HOCKEY_FMT
    "Сегодня %u мин (это максимум)",  // S_HOCKEY_MAX_FMT
    "ДРУЗЬЯ",  // S_HUB_LINK
    "Положи платы рядом",  // S_HUB_LINK_HINT
    "Ищу друзей...",  // S_LINK_WAITING
    "Пока никого нет",  // S_LINK_NOBODY
    "Нажми: дружить",  // S_LINK_TAP
    "Друг, на связи",  // S_LINK_FRIEND_OK
    "Друг",  // S_LINK_FRIEND
    "Связать снова",  // S_LINK_REPAIR
    "Далеко",  // S_LINK_FAR
    "Нужно обновить",  // S_LINK_UPDATE
    "Тренер %s",  // S_LINK_ASK_FMT
    "Дружим?",  // S_LINK_ASK2
    "хочет дружить",  // S_LINK_ASKED2
    "Ждём ответа ДА...",  // S_LINK_WAIT_YES
    "Одинаково на обеих?",  // S_LINK_CODE_HINT
    "Теперь дружим с %s!",  // S_LINK_DONE_FMT
    "Не вышло, попробуй ещё",  // S_LINK_FAIL
    "Друг отказался",  // S_LINK_SAID_NO
    "Связать снова?",  // S_LINK_REPAIR_Q
    "Список друзей полон",  // S_LINK_FULL
    "ИГРАТЬ",  // S_FR_PLAY
    "Попрыгать вместе",  // S_FR_PLAY_SUB
    "ПОДАРОК",  // S_FR_GIFT
    "Из твоей сумки",  // S_FR_GIFT_SUB
    "ЗАБЕГ",  // S_FR_RACE
    "Виды турнира",  // S_FR_RACE_SUB
    "АРЕНА",  // S_FR_GYM
    "Твои 2 + друга 1",  // S_FR_GYM_SUB
    "ФОТО",  // S_FR_PHOTO
    "Уже %u",  // S_FR_PHOTO_SUB_FMT
    "Другу нужно обновление",  // S_FR_OLD
    "Оба нажмите на покемонов!",  // S_FR_HIFIVE_HINT
    "Дай пять!",  // S_FR_HIFIVE
    "Выбери подарок",  // S_FR_GIFT_PICK
    "Твоя сумка пуста",  // S_FR_GIFT_EMPTY
    "Подарить?",  // S_FR_GIFT_Q
    "Ждём друга...",  // S_FR_GIFT_WAIT
    "%s дарит тебе",  // S_FR_GIFT_IN_FMT
    "%s. Взять?",  // S_FR_GIFT_IN2_FMT
    "Подарок доставлен!",  // S_FR_GIFT_SENT
    "Не взяли: вернулся в сумку",  // S_FR_GIFT_BACK
    "Получено: %s",  // S_FR_GIFT_GOT_FMT
    "%s зовёт на забег",  // S_FR_RACE_IN_FMT
    "%s зовёт на арену",  // S_FR_GYM_IN_FMT
    "%s - идём?",  // S_FR_GO_Q_FMT
    "Ждём друга...",  // S_FR_WAIT_FRIEND
    "Друг сейчас занят",  // S_FR_BUSY
    "Покемон друга сейчас не может",  // S_FR_CANT
    "Друг ушёл",  // S_FR_GONE
    "Выбери 1 с фермы",  // S_PICK_ONE
    "Победили вместе!",  // S_FR_WON
    "В этот раз проиграли",  // S_FR_LOST
    "Пока нет фото",  // S_FR_NO_PHOTOS
    "Бежим!",  // S_FR_RUN
    "Лови!",  // S_FR_CATCH
    "Танцуем!",  // S_FR_DANCE
    "ВСТРЕЧА",  // S_LINK_TITLE
    "Встречи и почта",  // S_HUB_FRIENDS_SUB
    "Визит, открытка, подарок",  // S_ML_READY
    "Сначала встретьтесь",  // S_ML_NEED_MEET
    "Пока нет друзей",  // S_ML_NO_FRIENDS
    "ОБНОВИТЬ",  // S_ML_SYNC
    "Скоро обновится",  // S_ML_SYNCING
    "В ГОСТИ",  // S_ML_VISIT
    "Отправь напарника",  // S_ML_VISIT_SUB
    "ОТКРЫТКА",  // S_ML_CARD
    "Её отнесёт посыльный",  // S_ML_CARD_SUB
    "ПОДАРОК",  // S_ML_GIFT
    "В пути: %u",  // S_ML_ONWAY_FMT
    "Выбери посыльного",  // S_ML_PICK_MSGR
    "Что написать?",  // S_ML_PICK_PHRASE
    "Выбери картинку",  // S_ML_PICK_STICKER
    "%s отнесёт",  // S_ML_CARRIES_FMT
    "Отправить?",  // S_ML_SEND_Q
    "К %s в гости?",  // S_ML_VISIT_Q_FMT
    "Отправлено! Придёт при обновлении",  // S_ML_SENT
    "Слишком много писем, подожди",  // S_ML_FULL
    "Хватит визитов на сегодня",  // S_ML_LIMIT
    "От %s:",  // S_ML_FROM_CARD_FMT
    "%s дарит:",  // S_ML_FROM_GIFT_FMT
    "К тебе от %s пришёл %s!",  // S_ML_VISITED_FMT
    "Подарок вернулся в сумку",  // S_ML_BACK
    "Нажми: открыть",  // S_ML_TAP
    "Привет!",  // S_PH_HELLO
    "Скучаю!",  // S_PH_MISS
    "Давай играть!",  // S_PH_PLAY
    "До завтра!",  // S_PH_TOMORROW
    "Доброе утро!",  // S_PH_MORNING
    "Сладких снов!",  // S_PH_DREAMS
    "Спасибо!",  // S_PH_THANKS
    "У тебя получится!",  // S_PH_CHEER
    "С днём рождения!",  // S_PH_BIRTHDAY
    "Отличный был день!",  // S_PH_HAPPY
    "Победа в шахматах сегодня!",  // S_PH_CHESS
    "Мой покемон развился!",  // S_PH_EVOLVED
    "КОПИЯ",  // S_BACKUP
    "СОХРАНИТЬ",  // S_BK_SAVE
    "Сохранить новую копию?",  // S_BK_SAVE_Q
    "Копия сохранена",  // S_BK_SAVED
    "Ошибка копии",  // S_BK_FAIL
    "НАГРАДА",  // S_REWARD_BANNER
    "+%u очк. (%u сегодня)",  // S_REWARD_FMT
    "Хоккей +%u  Награда +%u",  // S_BOOK_EXTRA_FMT
    "Нельзя эволюционировать во сне",  // S_EVO_ASLEEP
    "Следующая форма уже на ферме",  // S_EVO_FARM
    "Город обновлён",  // S_PLACE_OK
    "Город не найден",  // S_PLACE_BAD
    "ЗЕЛЬЕ ВЫНОСЛ.",  // S_ITEM_POTION_END
    "ГРОМКО",  // S_VOL_HIGH
    "СРЕДНЕ",  // S_VOL_MED
    "ТИХО",  // S_VOL_LOW
    "%uч %uмин до Ур.%u",  // S_NEXT_LVL_H_FMT
    "Сначала настрой WI-FI",  // S_ML_NO_WIFI
    "Собери 10 покемонов из",  // S_UNLOCK_EASY_HINT
    "МЯТА",  // S_ITEM_MINT
    "Такой уже есть на ферме",  // S_FARM_HAS_ONE
    "ОБМЕН",  // S_FR_TRADE
    "Обменяй покемона с фермы",  // S_FR_TRADE_SUB
    "%s хочет обменять:",  // S_FR_TRADE_IN_FMT
    "Обменять!",  // S_FR_TRADE_GO
    "Теперь у тебя %s!",  // S_FR_TRADE_GOT_FMT
    "В этот раз без обмена",  // S_FR_TRADE_NO
    "У %s такой есть",  // S_FR_TRADE_HAS_FMT
    "Выбери другого",  // S_FR_TRADE_SAME
    "ШАЙНИ-КОНФЕТА",  // S_ITEM_SHINY_CANDY
    "%s теперь шайни!",  // S_SHINY_NOW_FMT
    "У него нет шайни-окраса",  // S_NO_SHINY_ART
    "Позвать в гости",  // S_G_INVITE
    "Можно позвать",  // S_G_READY
    "%s: до %u:00",  // S_G_WAIT_FMT
    "Ждём %s",  // S_G_LATE_FMT
    "%s в гостях",  // S_G_STAYING_FMT
    "%s: в другой раз",  // S_G_DECLINED_FMT
    "Снова через %u ч",  // S_G_AGAIN_FMT
    "%s: в пути",  // S_G_TRAVEL_FMT
    "%s: ещё %u ч",  // S_G_AT_FMT
    "%s у %s",  // S_G_AWAY_FMT
    "Целый день",  // S_G_STAY
    "С ночёвкой",  // S_G_NIGHT
    "Рабочий день",  // S_G_WORK
    "Дома сегодня в %u:00",  // S_G_TODAY_FMT
    "Дома завтра в %u:00",  // S_G_TOMORROW_FMT
    "Дома послезавтра в %u:00",  // S_G_LATER_FMT
    "С %u:00",  // S_G_FROM_FMT
    "Позвать %s?",  // S_G_ASK_FMT
    "%s зовёт твоего покемона!",  // S_G_INVITED_FMT
    "Выбери",  // S_G_PICK
    "В другой раз",  // S_G_NEXT_TIME
    "Отправить %s к %s?",  // S_G_GO_FMT
    "Выбери нового друга",  // S_G_NEW_COMP
    "Нужен друг с фермы",  // S_G_NEED_COMP
    "К нам от %s приехал %s!",  // S_GS_WELCOME
    "Пока!",  // S_GS_BYE
    "Ждёт друга, чтобы поиграть",  // S_GS_WAIT
    "Я вернулся!",  // S_GS_BACK
    "Мы забили голов: %u!",  // S_GS_GOALS
    "Спали в кроватках у лампы.",  // S_GS_BEDS
    "Уложили кирпичей: %u!",  // S_GS_BRICKS
    "Подарок команде: %s",  // S_COOP_GIFT_FMT
    "Сегодня подарков больше нет",  // S_COOP_GIFT_DONE
    "Здесь ты уже побеждал",  // S_COOP_HAD
    "ВИД",  // S_VIEW_SCENE
    "ДВОР",  // S_VIEW_YARD
    "Незнакомцы",  // S_REL_STRANGER
    "Знакомые",  // S_REL_KNOWN
    "Друзья",  // S_REL_FRIEND
    "Неразлучные",  // S_REL_CLOSE
    "ПОЛОЖИТЬ",  // S_NEST_PUT
    "Осталось дней: %u",  // S_NEST_DAYS_FMT
    "Готово! Коснись яйца",  // S_NEST_READY
    "Уже лежат 3 яйца",  // S_NEST_FULL
    "Новых нет: открой регион",  // S_NEST_LOCKED
    "Найдено яйцо!",  // S_NEST_FOUND
    "На день меньше ждать",  // S_NEST_POTION
    "Одно в день на яйцо",  // S_NEST_TODAY
    "Нажми!",  // S_NEST_TAP
    "Во дворе нет яиц",  // S_NEST_NONE
    "Какое яйцо?",  // S_NEST_WHICH
    "Разбудить?",  // S_NEST_WAKE
    "Останется последний",  // S_NEST_LAST
    "Открыть это яйцо?",  // S_NEST_OPEN
    "Новых нет",  // S_NEST_NONEW
    "Тебе 3 яйца!",  // S_NEST_GIFT
    "В твоей сумке",  // S_NEST_BAG
    "Яйца ждут",  // S_NEST_ROW
    "НОВЫЙ!",  // S_HATCH_NEW
    "Обычный",  // S_RAR_COMMON
    "Редкий",  // S_RAR_RARE
    "Легендарный",  // S_RAR_LEGEND
    "Малыш едет на ферму",  // S_HATCH_FARM
    "%s уже там",  // S_HATCH_WHY_FMT
    "Пойдём домой?",  // S_TRIP_HOME_Q
    "Идти целый день",  // S_TRIP_DAY
    "Дома завтра в 7 утра",  // S_TRIP_TMRW
    "Дома сегодня в 7 утра",  // S_TRIP_TODAY
    "ДОМОЙ",  // S_TRIP_HOME
    "ОСТАТЬСЯ",  // S_TRIP_STAY
    "Идём домой",  // S_TRIP_GOING
    "ЕДЕМ ДАЛЬШЕ",  // S_TRIP_KEEP
    "Отправимся в путь?",  // S_TRIP_GO_Q
    "Каждый день новое место",  // S_TRIP_GO_HINT
    "Карт пока нет",  // S_TRIP_NO_MAPS
    "Карты надо обновить",  // S_TRIP_OLD_MAPS
    "Мы на месте!",  // S_TRIP_HERE
    "Мы дома!",  // S_TRIP_BACK
    "Ясно",  // S_SKY_CLEAR
    "Облачно",  // S_SKY_CLOUDY
    "Туман",  // S_SKY_FOG
    "Дождь",  // S_SKY_RAIN
    "Снег",  // S_SKY_SNOW
    "Гроза",  // S_SKY_STORM
    "День",  // S_SKY_DAY
    "Вечер",  // S_SKY_DUSK
    "Ночь",  // S_SKY_NIGHT
    "Утро",  // S_SKY_DAWN
    "Новый штамп!",  // S_STAMP_NEW
    "Штамп уже есть",  // S_STAMP_HAD
    "АТЛАС",  // S_HUB_MAPBOOK
    "Штампы %u",  // S_STAMPS_TOTAL_FMT
    "Штампы %u/%u",  // S_MAP_STAMPS_FMT
    "Ещё не открыто",  // S_MAP_LOCKED
    "Пока нет открыток",  // S_MAP_NO_CARDS
    "нажми: открытки",  // S_MAP_HINT
    "ХИСУИ",  // S_MAP_ZONE5
    "ВИД - когда вылупятся яйца",  // S_VIEW_EGGS
    "ВИД - когда будем дома",  // S_VIEW_TRIP
    "Проверь SD-карту",  // S_TRIP_CHECK_SD
    "Вставь SD и перезапусти",  // S_TRIP_RESTART
    "Карты путешествий %d/%d",  // S_TRIP_PACKS
    "нет %s",  // S_TRIP_MISSING
    "обновить %s",  // S_TRIP_UPDATE
    "Больше нет",  // S_NONE
    "Сегодня уже сыт",  // S_FRUIT_FULL_FARM
    "ГОЛОС",  // S_VZ_TITLE
    "Держи и говори",  // S_VZ_HOLD
    "Отпусти в конце",  // S_VZ_REC
    "Держи подольше",  // S_VZ_SHORT
    "Нажми и слушай",  // S_VZ_TAP
    "Заново",  // S_VZ_AGAIN
    "Послать",  // S_VZ_SEND
    "Прошлое письмо",  // S_VZ_LAST
    "Включи звук",  // S_VZ_MUTE
    "Сбой микрофона",  // S_VZ_NOMIC
    "Голос от %s",  // S_VZ_FROM_FMT
    "Я: %s",  // S_ME_FMT
    "МОЁ ИМЯ:",  // S_MY_NAME
    "ПРОЗВИЩЕ:",  // S_NICK
    "Готово! Друзья увидят",  // S_NAME_SAVED
    "Не сохранилось",  // S_NAME_FAIL
    "Таймер игры",  // S_PT_TITLE
    "Задай код родителя",  // S_PT_CHOOSE
    "Введи ещё раз",  // S_PT_AGAIN
    "Код родителя",  // S_PT_CODE
    "Коды не совпали",  // S_PT_MISMATCH
    "Неверный код",  // S_PT_WRONG
    "Подожди минуту",  // S_PT_WAIT
    "Выбери другой код",  // S_PT_OTHER
    "Игра",  // S_PT_PLAY
    "Отдых",  // S_PT_REST
    "Сразу отдых",  // S_PT_NOW
    "СТАРТ",  // S_PT_START
    "СТОП",  // S_PT_STOP
    "Сменить код",  // S_PT_CHG
    "Таймер запущен",  // S_PT_STARTED
    "Таймер выключен",  // S_PT_STOPPED
    "Код сохранён",  // S_PT_CODE_OK
    "Осталось 5 минут",  // S_PT_WARN5
    "Осталась 1 минута",  // S_PT_WARN1
    "Время отдыха",  // S_PT_REST_TITLE
    "Через %u мин",  // S_PT_BACK_M_FMT
    "Через %uч %uм",  // S_PT_BACK_HM_FMT
    "Через %u ч",  // S_PT_BACK_H_FMT
    "Пора играть!",  // S_PT_DONE
    "%uч %uм",  // S_PT_HM_FMT
  },
  // ---------------- NL ----------------
  // Neerlandes en CP437 como los otros latinos. Lo juega un nino que aprende a leer:
  // palabras cortas y corrientes. Pokemon, lideres y medallas de gimnasio en ingles
  // (los juegos no tienen version neerlandesa).
  {
    "Evolueert!",  // S_EVOLVING
    "Mjam mjam!",  // S_EATING
    "Dat is fijn!",  // S_LIKES
    "Heeft honger!",  // S_HUNGRY
    "Moet in bad!",  // S_NEEDS_BATH
    "Helemaal op...",  // S_EXHAUSTED
    "Verdrietig...",  // S_SAD
    "Een beetje dik...",  // S_CHUBBY
    "Een SHINY!!",  // S_IS_SHINY
    "Helemaal blij",  // S_HAPPY
    "BEDANKT! Tot in de wei!",  // S_FAREWELL
    "Weggelopen...",  // S_RUNAWAY
    "Dag! Nog even zwaaien!",  // S_GOODBYE
    "EI",  // S_EGG_HDR
    "Legendarisch ei!?",  // S_EGG_LEGEND
    "Zeldzaam ei!",  // S_EGG_RARE
    "Tik op het ei...",  // S_EGG_TOUCH
    "Het beweegt!",  // S_EGG_MOVES
    "Nog heel even!",  // S_EGG_ALMOST
    "POKEDEX %u/1025",  // S_POKEDEX_FMT
    "%s%s Lv.%u",  // S_NAME_FMT
    "%s vrijlaten?",  // S_RELEASE_FMT
    "JA",  // S_YES
    "NEE",  // S_NO
    "OPTIES",  // S_SET_TIME
    "Veeg op: terug",  // S_CLOCK_CANCEL
    "Taal",  // S_LANG_LABEL
    "MEDAILLE!",  // S_MEDAL_BANNER
    "TE GEK!",  // S_GREAT
    "%u DAGEN OP RIJ!",  // S_STREAK_DAYS_FMT
    "REEKS %u  beste %u",  // S_STREAK_FMT
    "BAND",  // S_VIN
    "%lu dagen oud",  // S_INFO_FMT
    "Nieuwe naam? Tik erop!",  // S_RENAME_HINT
    "KRACHTEN",  // S_BATTLE
    "KRA",  // S_STAT_ATK
    "FIT",  // S_STAT_DEF
    "SNL",  // S_STAT_SPE
    "GEW",  // S_STAT_WGT
    "MEDAILLES %d/%d",  // S_MEDALS_FMT
    "Tik: terug",  // S_BACK
    "NAAM:",  // S_NAME
    "Tik: terug",  // S_DETAIL_BACK
    "ETEN",  // S_BAR_FOOD
    "BLIJ",  // S_BAR_JOY
    "ENE",  // S_BAR_ENE
    "BAD",  // S_BAR_HYG
    "VOORTGANG",  // S_PROGRESS
    "Lv.%u",  // S_LVL_FMT
    "%u min tot Lv.%u",  // S_NEXT_LVL_FMT
    "EVOLUTIE",  // S_EVO_LABEL
    "Eindvorm",  // S_FINAL_FORM
    "Klaar om te evolueren!",  // S_EVO_READY
    "Evolutie: elk balkje 40 of meer",  // S_EVO_BLOCKED
    "Nog %u dagen en %u uur",  // S_EVO_IN_FMT
    "Foutjes: %u",  // S_MISTAKES_FMT
    "GELUID",  // S_SND_ON
    "STIL",  // S_SND_OFF
    "EVOLUEER!",  // S_EVO_TAP
    "%s wil met pensioen",  // S_FAREWELL_BTN
    "%s voelt zich alleen...",  // S_RUNAWAY_BTN
    "Evolueren?",  // S_EVO_Q
    "Zo blijven",  // S_EVO_KEEP
    "Wonen in de wei?",  // S_FAR_Q
    "Naar de wei",  // S_FAR_GO
    "Samen blijven",  // S_FAR_STAY
    "Kies je Pok\202mon",  // S_CHOOSE_STARTER
    "Geen plaatjes",  // S_NO_SPRITES
    "Zet ze op de SD-kaart",  // S_LOAD_SPRITES
    "Voelt zich ziek",  // S_SICK
    "Bewaren",  // S_COLLECT
    "Vrijlaten",  // S_RELEASE
    "WEI %u",  // S_FARM_FMT
    "De wei is leeg",  // S_FARM_EMPTY
    "Wisselen",  // S_SWAP
    "Broed eerst het ei uit",  // S_HATCH_FIRST
    "Naar de wei!",  // S_TO_FARM
    "SD-kaart nodig",  // S_NEED_SD
    "KANTO",  // S_REGION_1
    "JOHTO",  // S_REGION_2
    "HOENN",  // S_REGION_3
    "SINNOH",  // S_REGION_4
    "UNOVA",  // S_REGION_5
    "KALOS",  // S_REGION_6
    "ALOLA",  // S_REGION_7
    "GALAR",  // S_REGION_8
    "PALDEA",  // S_REGION_9
    "WINKEL  %ld",  // S_SHOP_FMT
    "TAS",  // S_BAG
    "SNOEPJE",  // S_ITEM_CANDY
    "MEDICIJN",  // S_ITEM_MEDICINE
    "KRACHTDRANK",  // S_ITEM_POTION_STR
    "SNELDRANKJE",  // S_ITEM_POTION_SPD
    "AMULET",  // S_ITEM_SHINY_CHARM
    "EI",  // S_ITEM_EGG_COMMON
    "ZELDZAAM EI",  // S_ITEM_EGG_RARE
    "LEGENDE-EI",  // S_ITEM_EGG_LEGEND
    "Gekocht!",  // S_BOUGHT
    "Te weinig punten",  // S_NO_POINTS
    "Op! Naar de winkel",  // S_NONE_LEFT
    "Klaar!",  // S_USED
    "Kan niet hoger",  // S_MAXED
    "Niet ziek",  // S_NOT_SICK
    "Voor het volgende ei",  // S_CHARM_AUTO
    "Geen maatje",  // S_NO_PARTNER
    "Kies een ei",  // S_PICK_EGG
    "WINKEL",  // S_GO_SHOP
    "Van %u won je er %u",  // S_REPORT_FMT
    "+%ld punten",  // S_REPORT_PTS_FMT
    "Nieuw record!",  // S_REPORT_BEST
    "WI-FI",  // S_WIFI_SETUP
    "Telefoon: kies TamaPoke",  // S_WIFI_HINT1
    "Open 192.168.4.1",  // S_WIFI_HINT2
    "Wifi ingesteld",  // S_WIFI_SAVED
    "Uitslagen ophalen...",  // S_SYNCING
    "Niet gelukt",  // S_SYNC_FAIL
    "Gelukkig nieuwjaar",  // S_HOL_NEWYEAR
    "Fijn maannieuwjaar!",  // S_HOL_CNY
    "Lantaarnfeest!",  // S_HOL_LANTERN
    "Fijne Valentijnsdag!",  // S_HOL_VALENTINE
    "Vrolijk Pasen!",  // S_HOL_EASTER
    "Fijne Moederdag!",  // S_HOL_MOTHER
    "Drakenbootfeest!",  // S_HOL_DRAGONBOAT
    "Fijne Vaderdag!",  // S_HOL_FATHER
    "Fijne Canada Day!",  // S_HOL_CANADA
    "Fijn Maanfeest!",  // S_HOL_MIDAUTUMN
    "Fijne Thanksgiving!",  // S_HOL_THANKSGIVING
    "Fijn Halloween!",  // S_HOL_HALLOWEEN
    "Fijne kerstdagen!",  // S_HOL_CHRISTMAS
    "Gefeliciteerd, %s!",  // S_HOL_BIRTHDAY
    "%s-DEX VOL!",  // S_REGION_DONE_FMT
    "+%d punten  Shiny-ei!",  // S_REGION_REWARD_FMT
    "SHINY LEGENDE",  // S_ITEM_EGG_REGION
    "Dol op regen!",  // S_WX_LIKE_RAIN
    "Bah, regen...",  // S_WX_HATE_RAIN
    "Sneeuw! Leuk!",  // S_WX_LIKE_SNOW
    "Brr... wat koud!",  // S_WX_COLD
    "Lekker zonnetje!",  // S_WX_LIKE_SUN
    "VANDAAG %lu PASSEN",  // S_STEPS_FMT
    "ALBUM",  // S_ALBUM
    "ALBUM %d",  // S_ALBUM_FMT
    "Album is nog leeg",  // S_ALBUM_EMPTY
    "Woont in de wei",  // S_END_FAREWELL
    "Weggelopen",  // S_END_RUNAWAY
    "Vrijgelaten",  // S_END_RELEASE
    "Naar de wei",  // S_END_FARM
    "Rustig",  // S_NAT_EASY
    "Smulpaap",  // S_NAT_GLUTTON
    "Speels",  // S_NAT_PLAYFUL
    "Netjes",  // S_NAT_TIDY
    "Lui",  // S_NAT_LAZY
    "Goedemorgen!",  // S_SAY_MORNING
    "Ik krijg slaap...",  // S_SAY_NIGHT
    "Ik wil een bes...",  // S_SAY_HUNGRY
    "Nu in bad?",  // S_SAY_DIRTY
    "Speel je mee?",  // S_SAY_BORED
    "Zo moe...",  // S_SAY_TIRED
    "Je won %u potjes!",  // S_SAY_CHESS_WIN_FMT
    "Leuke potjes gisteren!",  // S_SAY_CHESS_PLAYED
    "Ik hou van je, %s!",  // S_SAY_LOVE
    "Hoi!",  // S_SAY_HI
    "Mijn buik knort",  // S_SAY_GLUTTON
    "Kom je spelen?",  // S_SAY_PLAYFUL
    "Ik ben graag schoon",  // S_SAY_TIDY
    "Nog vijf minuutjes",  // S_SAY_LAZY
    "Wat een mooie dag!",  // S_SAY_EASY
    "Strik",  // S_ACC_BOW
    "Bloem",  // S_ACC_FLOWER
    "Pet",  // S_ACC_CAP
    "Heksenhoed",  // S_ACC_WITCH
    "Hoge hoed",  // S_ACC_TOPHAT
    "Kroon",  // S_ACC_CROWN
    "VERKLEDEN",  // S_ACCESSORIES
    "VAN JOU",  // S_OWNED
    "DRAAGT NU",  // S_WEARING
    "Opgezet!",  // S_PUT_ON
    "Afgezet",  // S_TAKE_OFF
    "%s komt op bezoek!",  // S_VISIT_FMT
    "Nog geen kopie",  // S_NO_BACKUP
    "Deze kopie terugzetten?",  // S_RESTORE_Q
    "Terugzetten...",  // S_RESTORING
    "Wat fijn!",  // S_SAY_STROKE
    "VERSE OOGST!",  // S_HARVEST
    "+%u pt",  // S_HARVEST_PTS_FMT
    "Hihi!",  // S_SAY_HEAD
    "Hihihi!",  // S_SAY_BELLY
    "Haha, dat kietelt!",  // S_SAY_TICKLE
    "H\202, hou op!",  // S_SAY_ANNOYED
    "Woehoe!",  // S_SAY_SPIN
    "Lekker!",  // S_SAY_YUM
    "Wat leuk!",  // S_SAY_FUN
    "*even rekken*",  // S_SAY_STRETCH
    "Medicijn geslikt!",  // S_SAY_SELFMED
    "BROEDDRANK",  // S_ITEM_POTION_HATCH
    "Nu niet nodig",  // S_CANT_USE
    "OP SLOT",  // S_REGION_LOCKED
    "Vind alle Pok\202mon uit de eieren van",  // S_UNLOCK_HINT
    "NIEUWE REGIO!",  // S_REGION_UNLOCK
    "%u%% minder snel moe",  // S_FX_STA_FMT
    "%u%% minder snel sip",  // S_FX_VIT_FMT
    "%u%% minder vaak ziek",  // S_FX_RES_FMT
    "%u-%u",  // S_DATE_FMT
    "ZO",  // S_WD_0
    "MA",  // S_WD_1
    "DI",  // S_WD_2
    "WO",  // S_WD_3
    "DO",  // S_WD_4
    "VR",  // S_WD_5
    "ZA",  // S_WD_6
    "CIJFERS",  // S_STATS
    "Verzorgd",  // S_ST_RAISED
    "Pok\202dex",  // S_ST_DEX
    "Shiny",  // S_ST_SHINY
    "Regio's open",  // S_ST_UNLOCKED
    "Regio's klaar",  // S_ST_DONE
    "Langste reeks",  // S_ST_STREAK
    "Medailles",  // S_ST_MEDALS
    "Stappen",  // S_ST_STEPS
    "Schaakpunten",  // S_ST_CHESS
    "Wei",  // S_ST_FARM
    "Tik: open",  // S_TAP_OPEN
    "BIJWERKEN",  // S_SYNC_NOW
    "Niks nieuws",  // S_SYNC_NONE
    "en je naam op chess.com",  // S_WIFI_HINT3
    "Vul je chess.com-naam in bij wifi",  // S_NEED_CHESS
    "10.000 stappen +10 punten",  // S_SAY_STEP_BONUS
    "EROPUIT",  // S_HUB_TITLE
    "TOERNOOI",  // S_HUB_SPORTS
    "Win een Mega-steen",  // S_HUB_SPORTS_HINT
    "Slaapt...",  // S_ASLEEP
    "Veeg rechts: terug",  // S_SWIPE_R_BACK
    "MEGA-STEEN",  // S_ITEM_MEGA_STONE
    "MEGA %s%s",  // S_MEGA_NAME_FMT
    "Geen Mega-vorm",  // S_MEGA_NO_FORM
    "Al Mega",  // S_MEGA_ALREADY
    "MEGA-EVOLUTIE!",  // S_SAY_MEGA
    "Weer normaal",  // S_SAY_MEGA_END
    "REN 100 m",  // S_EV_SPRINT
    "HORDEN",  // S_EV_HURDLES
    "ZWEM 50 m",  // S_EV_SWIM
    "VERSPRINGEN",  // S_EV_LONGJUMP
    "HOOGSPRINGEN",  // S_EV_HIGHJUMP
    "Snelheid telt",  // S_HOW_SPRINT
    "Rennen en springen",  // S_HOW_HURDLES
    "Snelheid en conditie",  // S_HOW_SWIM
    "Kracht en snelheid",  // S_HOW_LONGJUMP
    "Kracht telt",  // S_HOW_HIGHJUMP
    "Tik: start",  // S_TAP_START
    "START!",  // S_GO
    "GOUD!",  // S_GOLD
    "ZILVER",  // S_SILVER
    "BRONS",  // S_BRONZE
    "Mega-steen gewonnen!",  // S_GOT_STONE
    "Steen van vandaag binnen",  // S_STONE_TODAY
    "%u,%u s",  // S_SECS_FMT
    "%u,%02u m",  // S_METERS_FMT
    "tegen %s & %s",  // S_VS_FMT
    "Te moe",  // S_TOO_TIRED
    "JIJ",  // S_YOU
    "Bonus: Elektro, Vechten",  // S_BONUS_SPRINT
    "Bonus: Vechten, Insect",  // S_BONUS_HURDLES
    "Bonus: Water, IJs",  // S_BONUS_SWIM
    "Bonus: Vechten, Vliegen",  // S_BONUS_LONGJUMP
    "Bonus: Vliegen, Psycho",  // S_BONUS_HIGHJUMP
    "Jij +%u%%",  // S_BONUS_UP_FMT
    "Jij -%u%%",  // S_BONUS_DOWN_FMT
    "In het gras: ",  // S_GRASS_FOUND
    "Code stappenteller",  // S_ST_PHONE
    "TILLEN",  // S_EV_LIFT
    "KLIMMEN",  // S_EV_CLIMB
    "DUIKEN",  // S_EV_DIVE
    "SCHAATSEN",  // S_EV_SKATE
    "FAKKELLOOP",  // S_EV_TORCH
    "VELDLOOP",  // S_EV_TRAIL
    "Kracht telt",  // S_HOW_LIFT
    "Kracht en snelheid",  // S_HOW_CLIMB
    "Techniek telt",  // S_HOW_DIVE
    "Snelheid telt",  // S_HOW_SKATE
    "Conditie telt",  // S_HOW_TORCH
    "Van alles wat",  // S_HOW_TRAIL
    "Bonus: Vechten, Staal, Steen",  // S_BONUS_LIFT
    "Bonus: Steen, Grond, Insect",  // S_BONUS_CLIMB
    "Bonus: Water, Psycho, Vliegen",  // S_BONUS_DIVE
    "Bonus: IJs, Fee",  // S_BONUS_SKATE
    "Bonus: Vuur, Draak",  // S_BONUS_TORCH
    "Bonus: Duister, Geest, Gif",  // S_BONUS_TRAIL
    "%u kg",  // S_KG_FMT
    "%u,%u pt",  // S_PTS_FMT
    "%u:%02u",  // S_MINSEC_FMT
    "GYMS",  // S_GYMS
    "%s GYMS",  // S_GYMS_TITLE_FMT
    "Badges %u/8",  // S_BADGES_FMT
    "LEAGUE",  // S_LEAGUE
    "KAMPIOEN",  // S_CHAMPION
    "Veeg voor regio's",  // S_GYMS_HINT
    "Win eerst alle 8 badges",  // S_LEAGUE_LOCKED
    "Vandaag al geprobeerd",  // S_GYM_TRIED
    "Win eerst de vorige badge",  // S_GYM_NEED_BADGE
    "Wei: 2 Pok\202mon nodig",  // S_NEED_FARM2
    "Elite Four",  // S_ELITE
    "Kampioen",  // S_CHAMP_ROLE
    "UITDAGEN",  // S_CHALLENGE
    "NOG EENS",  // S_REMATCH
    "KIES 2",  // S_PICK_TWO
    "VERDER",  // S_NEXT
    "TEAM",  // S_LINEUP
    "Tik om te wisselen",  // S_LINEUP_HINT
    "START",  // S_START
    "%s  Ronde %u/3",  // S_ROUND_FMT
    "Je wint!",  // S_ROUND_WON
    "Verloren",  // S_ROUND_LOST
    "Tik en ga door",  // S_TAP_NEXT
    "%s verdiend!",  // S_GOT_BADGE_FMT
    "Ook: %s",  // S_ALSO_GOT_FMT
    "Verloren. Morgen weer!",  // S_GYM_LOST
    "KAMPIOEN!",  // S_LEAGUE_WON
    "League voorbij. Morgen weer!",  // S_LEAGUE_LOST
    "Normaal",  // S_TY_NORMAL
    "Vuur",  // S_TY_FIRE
    "Water",  // S_TY_WATER
    "Gras",  // S_TY_GRASS
    "Elektro",  // S_TY_ELECTRIC
    "IJs",  // S_TY_ICE
    "Vechten",  // S_TY_FIGHTING
    "Gif",  // S_TY_POISON
    "Grond",  // S_TY_GROUND
    "Vliegen",  // S_TY_FLYING
    "Psycho",  // S_TY_PSYCHIC
    "Insect",  // S_TY_BUG
    "Steen",  // S_TY_ROCK
    "Geest",  // S_TY_GHOST
    "Draak",  // S_TY_DRAGON
    "Duister",  // S_TY_DARK
    "Staal",  // S_TY_STEEL
    "Fee",  // S_TY_FAIRY
    "%u badges",  // S_BADGES_TOTAL_FMT
    "SPELEN",  // S_HUB_FUN
    "Vis, plant, graaf...",  // S_HUB_FUN_HINT
    "SPELEN  %ld",  // S_FUN_TITLE_FMT
    "TUIN",  // S_FUN_GARDEN
    "VISSEN",  // S_FUN_FISH
    "MIJN",  // S_FUN_MINE
    "SCHATTEN",  // S_FUN_QUEST
    "Gras, Insect, Grond, Gif of Fee",  // S_NEED_GARDEN
    "Kies Water, IJs of Draak",  // S_NEED_FISH
    "Kies Steen, Staal, Vechten of Vuur",  // S_NEED_MINE
    "Norm. Vlieg Elektro Psy Geest Duister",  // S_NEED_QUEST
    "Keuze uit %u",  // S_FUN_WHO_FMT
    "%u pt",  // S_PTS_COST_FMT
    "Schaak: dubbel geluk!",  // S_LUCK_WON
    "Geschaakt: 1 extra prijs",  // S_LUCK_PLAYED
    "Schaak voor extra geluk",  // S_LUCK_NONE
    "WIE GAAT?",  // S_WHO_GOES
    "Op schattenjacht",  // S_AWAY
    "Nog %u min",  // S_MIN_LEFT_FMT
    "Nog %u uur",  // S_HOURS_LEFT_FMT
    "%u rijp",  // S_RIPE_FMT
    "Terug! Pak alles",  // S_QUEST_BACK
    "PLANTEN",  // S_PLANT
    "GIETEN",  // S_WATER
    "OOGSTEN",  // S_REAP
    "Gesproeid",  // S_WATERED
    "Rijp!",  // S_RIPE
    "Stel de klok in",  // S_TIME_UNSET
    "GOOIEN",  // S_CAST
    "Wacht op een vis...",  // S_WAIT_BITE
    "Beet! Tik!",  // S_BITE
    "Goed gevist!",  // S_GREAT_CATCH
    "Een kleintje maar",  // S_SMALL_CATCH
    "GRAVEN",  // S_DIG
    "Tik op de steen!",  // S_TAP_ROCK
    "OP PAD",  // S_GO_OUT
    "Over 1 uur terug",  // S_BACK_IN_HOUR
    "OPHALEN",  // S_CLAIM
    "Er is al iemand op pad",  // S_QUEST_BUSY
    "Je krijgt",  // S_LOOT
    "KRACHTFRUIT",  // S_ITEM_FRUIT_STA
    "FITFRUIT",  // S_ITEM_FRUIT_RES
    "TEMPOFRUIT",  // S_ITEM_FRUIT_VIT
    "GOUDEN FRUIT",  // S_ITEM_FRUIT_GOLD
    "VIS",  // S_ITEM_FISH
    "PAREL",  // S_ITEM_PEARL
    "MEGA-SCHERF",  // S_ITEM_SHARD
    "WATEREI",  // S_ITEM_EGG_WATER
    "FOSSIELEI",  // S_ITEM_EGG_FOSSIL
    "Vandaag vol: alleen een hapje",  // S_FRUIT_FULL
    "10 scherven = 1 Mega-steen",  // S_SHARD_AUTO
    "KRA +3",  // S_FRUIT_STA_UP
    "FIT +3",  // S_FRUIT_RES_UP
    "SNL +3",  // S_FRUIT_VIT_UP
    "Alles +3, zo blij!",  // S_FRUIT_GOLD_UP
    "Dolblij!",  // S_PEARL_HAPPY
    "Mmm, buikje vol!",  // S_FISH_YUM
    "WEI",  // S_HUB_FARM
    "%u Pok\202mon",  // S_FARM_SUB_FMT
    "HERSTELLEN",  // S_RESTORE
    "x%u",  // S_OWN_FMT
    "Goed: %s, %s",  // S_GOOD_AT_FMT
    "HP %u  AAN %u  VER %u  SNL %u",  // S_BASE_FMT
    "KRA %u  FIT %u  SNL %u",  // S_TRAIN_FMT
    "Kies een ander team",  // S_GYM_TIP1
    "of train met fruit",  // S_GYM_TIP2
    "Badges",  // S_ST_BADGES
    "Leaguetitels",  // S_ST_CHAMP
    "Vondsten",  // S_ST_FUN
    "%u u",  // S_HOURS_FMT
    "%u min",  // S_MINS_FMT
    "Kopen (%u punten)?",  // S_BUY_FOR_FMT
    "Voor %u punten?",  // S_SPEND_Q_FMT
    "PUNTEN  %ld",  // S_BOOK_FMT
    "Deze week",  // S_THIS_WEEK
    "Schaken +%u, winst: %u",  // S_BOOK_CHESS_FMT
    "Stappen +%u  Rest +%u",  // S_BOOK_IN_FMT
    "Winkel -%u Spelen -%u",  // S_BOOK_OUT_FMT
    "Vorige week: +%u  -%u",  // S_BOOK_LAST_FMT
    "Schaken gaf je de meeste punten!",  // S_BOOK_CHESS_TOP
    "Schaak voor meer punten",  // S_BOOK_MORE_CHESS
    "VORIGE WEEK",  // S_WEEK_BANNER
    "Schaken +%u, betaald %u",  // S_WEEK_SUM_FMT
    "HOCKEY",  // S_HOCKEY_BANNER
    "Vandaag %u min, +%u pt",  // S_HOCKEY_FMT
    "Vandaag %u min (maximum bereikt)",  // S_HOCKEY_MAX_FMT
    "MAATJES",  // S_HUB_LINK
    "Schermen naast elkaar",  // S_HUB_LINK_HINT
    "Vrienden zoeken...",  // S_LINK_WAITING
    "Er is nog niemand",  // S_LINK_NOBODY
    "Vrienden? Tik hier",  // S_LINK_TAP
    "Vriend verbonden",  // S_LINK_FRIEND_OK
    "Vriend",  // S_LINK_FRIEND
    "Koppelen",  // S_LINK_REPAIR
    "Te ver weg",  // S_LINK_FAR
    "Update nodig",  // S_LINK_UPDATE
    "Trainer van %s",  // S_LINK_ASK_FMT
    "Vriend worden?",  // S_LINK_ASK2
    "wil vrienden worden",  // S_LINK_ASKED2
    "Wachten op JA...",  // S_LINK_WAIT_YES
    "Zijn de codes gelijk?",  // S_LINK_CODE_HINT
    "Nu vrienden met %s!",  // S_LINK_DONE_FMT
    "Mislukt. Probeer het weer",  // S_LINK_FAIL
    "Antwoord: nee",  // S_LINK_SAID_NO
    "Koppelen?",  // S_LINK_REPAIR_Q
    "Vriendenlijst is vol",  // S_LINK_FULL
    "SPELEN",  // S_FR_PLAY
    "Samen rondspringen",  // S_FR_PLAY_SUB
    "CADEAU",  // S_FR_GIFT
    "Uit je tas",  // S_FR_GIFT_SUB
    "RACEN",  // S_FR_RACE
    "Sportwedstrijden",  // S_FR_RACE_SUB
    "GYM",  // S_FR_GYM
    "Jij 2 + vriend 1",  // S_FR_GYM_SUB
    "FOTO'S",  // S_FR_PHOTO
    "Totaal: %u",  // S_FR_PHOTO_SUB_FMT
    "Je vriend moet updaten",  // S_FR_OLD
    "Tik allebei op je Pok\202mon!",  // S_FR_HIFIVE_HINT
    "High five!",  // S_FR_HIFIVE
    "Welk cadeau?",  // S_FR_GIFT_PICK
    "Je tas is leeg",  // S_FR_GIFT_EMPTY
    "Weggeven?",  // S_FR_GIFT_Q
    "Wacht op je vriend...",  // S_FR_GIFT_WAIT
    "%s stuurt je",  // S_FR_GIFT_IN_FMT
    "%s. Aannemen?",  // S_FR_GIFT_IN2_FMT
    "Cadeau bezorgd!",  // S_FR_GIFT_SENT
    "Niet gepakt. Terug in je tas",  // S_FR_GIFT_BACK
    "%s binnen!",  // S_FR_GIFT_GOT_FMT
    "%s wil racen",  // S_FR_RACE_IN_FMT
    "%s wil de Gym in",  // S_FR_GYM_IN_FMT
    "%s - ga je?",  // S_FR_GO_Q_FMT
    "Wacht op je vriend...",  // S_FR_WAIT_FRIEND
    "Je vriend is bezig",  // S_FR_BUSY
    "Die Pok\202mon kan nu niet mee",  // S_FR_CANT
    "Je vriend is weg",  // S_FR_GONE
    "Kies er 1 uit de wei",  // S_PICK_ONE
    "Samen gewonnen!",  // S_FR_WON
    "Dit keer verloren",  // S_FR_LOST
    "Nog geen foto's",  // S_FR_NO_PHOTOS
    "Ren!",  // S_FR_RUN
    "Vang!",  // S_FR_CATCH
    "Dans!",  // S_FR_DANCE
    "ONTMOET",  // S_LINK_TITLE
    "Bezoek en post",  // S_HUB_FRIENDS_SUB
    "Bezoek, kaart, cadeau",  // S_ML_READY
    "Ontmoet elkaar eerst",  // S_ML_NEED_MEET
    "Nog geen vrienden",  // S_ML_NO_FRIENDS
    "BIJWERKEN",  // S_ML_SYNC
    "Post komt zo",  // S_ML_SYNCING
    "BEZOEK",  // S_ML_VISIT
    "Stuur je Pok\202mon",  // S_ML_VISIT_SUB
    "POSTKAART",  // S_ML_CARD
    "Met de postbode mee",  // S_ML_CARD_SUB
    "CADEAU",  // S_ML_GIFT
    "%u onderweg",  // S_ML_ONWAY_FMT
    "Kies een postbode",  // S_ML_PICK_MSGR
    "Wat zeg je?",  // S_ML_PICK_PHRASE
    "Kies een plaatje",  // S_ML_PICK_STICKER
    "%s neemt het mee",  // S_ML_CARRIES_FMT
    "Versturen?",  // S_ML_SEND_Q
    "%s bezoeken?",  // S_ML_VISIT_Q_FMT
    "Verstuurd! Komt na het bijwerken aan",  // S_ML_SENT
    "Te veel post. Wacht even",  // S_ML_FULL
    "Genoeg bezoek vandaag",  // S_ML_LIMIT
    "Van %s:",  // S_ML_FROM_CARD_FMT
    "%s stuurt je:",  // S_ML_FROM_GIFT_FMT
    "%s stuurt %s op bezoek!",  // S_ML_VISITED_FMT
    "Een cadeau zit weer in je tas",  // S_ML_BACK
    "Tik op de post",  // S_ML_TAP
    "Hallo!",  // S_PH_HELLO
    "Ik mis je!",  // S_PH_MISS
    "Kom je spelen?",  // S_PH_PLAY
    "Tot morgen!",  // S_PH_TOMORROW
    "Goedemorgen!",  // S_PH_MORNING
    "Slaap lekker!",  // S_PH_DREAMS
    "Dank je wel!",  // S_PH_THANKS
    "Je kunt het!",  // S_PH_CHEER
    "Gefeliciteerd!",  // S_PH_BIRTHDAY
    "Wat een fijne dag!",  // S_PH_HAPPY
    "Ik won met schaken!",  // S_PH_CHESS
    "Pok\202mon ge\211volueerd!",  // S_PH_EVOLVED
    "KOPIE",  // S_BACKUP
    "OPSLAAN",  // S_BK_SAVE
    "Nieuwe kopie maken?",  // S_BK_SAVE_Q
    "Kopie gemaakt",  // S_BK_SAVED
    "Kopie mislukt",  // S_BK_FAIL
    "BELONING",  // S_REWARD_BANNER
    "+%u pt (%u vandaag)",  // S_REWARD_FMT
    "Hockey +%u  Beloning +%u",  // S_BOOK_EXTRA_FMT
    "Evolueren kan na het slapen",  // S_EVO_ASLEEP
    "Volgende vorm zit al in de wei",  // S_EVO_FARM
    "Stad opgeslagen",  // S_PLACE_OK
    "Stad onbekend",  // S_PLACE_BAD
    "FITDRANKJE",  // S_ITEM_POTION_END
    "HARD",  // S_VOL_HIGH
    "GEWOON",  // S_VOL_MED
    "ZACHT",  // S_VOL_LOW
    "%u u %u min tot Lv.%u",  // S_NEXT_LVL_H_FMT
    "Stel eerst wifi in",  // S_ML_NO_WIFI
    "Vind 10 Pok\202mon uit",  // S_UNLOCK_EASY_HINT
    "MUNT",  // S_ITEM_MINT
    "Al zo eentje in de wei",  // S_FARM_HAS_ONE
    "RUILEN",  // S_FR_TRADE
    "Ruil er 1 uit de wei",  // S_FR_TRADE_SUB
    "%s wil ruilen:",  // S_FR_TRADE_IN_FMT
    "Ruilen!",  // S_FR_TRADE_GO
    "Je kreeg %s!",  // S_FR_TRADE_GOT_FMT
    "Deze keer geen ruil",  // S_FR_TRADE_NO
    "%s heeft die al",  // S_FR_TRADE_HAS_FMT
    "Kies een andere",  // S_FR_TRADE_SAME
    "SHINY-SNOEPJE",  // S_ITEM_SHINY_CANDY
    "%s is nu Shiny!",  // S_SHINY_NOW_FMT
    "Geen Shiny-kleuren",  // S_NO_SHINY_ART
    "Uitnodigen",  // S_G_INVITE
    "Klaar voor bezoek",  // S_G_READY
    "%s: voor %u:00",  // S_G_WAIT_FMT
    "Wacht op %s",  // S_G_LATE_FMT
    "%s logeert",  // S_G_STAYING_FMT
    "%s: volgende keer",  // S_G_DECLINED_FMT
    "Over %u uur weer",  // S_G_AGAIN_FMT
    "%s is onderweg",  // S_G_TRAVEL_FMT
    "%s: nog %u uur",  // S_G_AT_FMT
    "%s is bij %s",  // S_G_AWAY_FMT
    "Een hele dag",  // S_G_STAY
    "Een logeerpartij",  // S_G_NIGHT
    "Een werkdag",  // S_G_WORK
    "Vandaag %u:00 terug",  // S_G_TODAY_FMT
    "Morgen %u:00 terug",  // S_G_TOMORROW_FMT
    "Overmorgen om %u:00 terug",  // S_G_LATER_FMT
    "Vanaf %u:00",  // S_G_FROM_FMT
    "%s uitnodigen?",  // S_G_ASK_FMT
    "%s nodigt je Pok\202mon uit!",  // S_G_INVITED_FMT
    "Kies er 1",  // S_G_PICK
    "Andere keer",  // S_G_NEXT_TIME
    "Mag %s naar %s?",  // S_G_GO_FMT
    "Kies een nieuw maatje",  // S_G_NEW_COMP
    "Maatje uit de wei nodig",  // S_G_NEED_COMP
    "%s laat %s hier logeren!",  // S_GS_WELCOME
    "Dag!",  // S_GS_BYE
    "Ik wacht op een speelmaatje",  // S_GS_WAIT
    "Ik ben terug!",  // S_GS_BACK
    "We maakten %u goals!",  // S_GS_GOALS
    "We sliepen in bedjes bij een lamp.",  // S_GS_BEDS
    "We metselden %u stenen!",  // S_GS_BRICKS
    "Teamcadeau: %s",  // S_COOP_GIFT_FMT
    "Vandaag geen cadeaus meer",  // S_COOP_GIFT_DONE
    "Hier won je al eerder",  // S_COOP_HAD
    "ZICHT",  // S_VIEW_SCENE
    "TUIN",  // S_VIEW_YARD
    "Nog nieuw",  // S_REL_STRANGER
    "Kennen elkaar",  // S_REL_KNOWN
    "Vrienden",  // S_REL_FRIEND
    "Beste vrienden",  // S_REL_CLOSE
    "NEERLEGGEN",  // S_NEST_PUT
    "Dagen te gaan: %u",  // S_NEST_DAYS_FMT
    "Klaar! Tik op het ei",  // S_NEST_READY
    "Er liggen al 3 eieren",  // S_NEST_FULL
    "Open eerst een regio",  // S_NEST_LOCKED
    "Je vond een ei!",  // S_NEST_FOUND
    "Een dag minder wachten",  // S_NEST_POTION
    "Eentje per dag per ei",  // S_NEST_TODAY
    "Tik mij",  // S_NEST_TAP
    "Geen ei in de tuin",  // S_NEST_NONE
    "Welk ei?",  // S_NEST_WHICH
    "Wakker maken?",  // S_NEST_WAKE
    "De laatste blijft",  // S_NEST_LAST
    "Dit ei openen?",  // S_NEST_OPEN
    "Niets meer",  // S_NEST_NONEW
    "3 eieren voor jou!",  // S_NEST_GIFT
    "In je tas",  // S_NEST_BAG
    "Eieren wachten",  // S_NEST_ROW
    "NIEUW!",  // S_HATCH_NEW
    "Gewoon",  // S_RAR_COMMON
    "Zeldzaam",  // S_RAR_RARE
    "Legendarisch",  // S_RAR_LEGEND
    "Baby gaat naar de wei",  // S_HATCH_FARM
    "%s is er al",  // S_HATCH_WHY_FMT
    "Naar huis gaan?",  // S_TRIP_HOME_Q
    "Het is een dag lopen",  // S_TRIP_DAY
    "Morgen om 7 uur thuis",  // S_TRIP_TMRW
    "Vandaag om 7 uur thuis",  // S_TRIP_TODAY
    "TERUG",  // S_TRIP_HOME
    "BLIJVEN",  // S_TRIP_STAY
    "Op weg naar huis",  // S_TRIP_GOING
    "DOORREIZEN",  // S_TRIP_KEEP
    "Op reis gaan?",  // S_TRIP_GO_Q
    "Elke dag een nieuwe plek",  // S_TRIP_GO_HINT
    "Nog geen kaarten",  // S_TRIP_NO_MAPS
    "De kaarten zijn te oud",  // S_TRIP_OLD_MAPS
    "We zijn er!",  // S_TRIP_HERE
    "Weer thuis!",  // S_TRIP_BACK
    "Helder",  // S_SKY_CLEAR
    "Bewolkt",  // S_SKY_CLOUDY
    "Mist",  // S_SKY_FOG
    "Regen",  // S_SKY_RAIN
    "Sneeuw",  // S_SKY_SNOW
    "Onweer",  // S_SKY_STORM
    "Dag",  // S_SKY_DAY
    "Avond",  // S_SKY_DUSK
    "Nacht",  // S_SKY_NIGHT
    "Ochtend",  // S_SKY_DAWN
    "Nieuwe stempel!",  // S_STAMP_NEW
    "Deze stempel heb je al",  // S_STAMP_HAD
    "KAARTBOEK",  // S_HUB_MAPBOOK
    "Stempels %u",  // S_STAMPS_TOTAL_FMT
    "Stempels %u/%u",  // S_MAP_STAMPS_FMT
    "Nog niet open",  // S_MAP_LOCKED
    "Nog geen kaarten",  // S_MAP_NO_CARDS
    "Tik: kaarten",  // S_MAP_HINT
    "HISUI",  // S_MAP_ZONE5
    "ZICHT als eieren uitkomen",  // S_VIEW_EGGS
    "ZICHT als we thuis zijn",  // S_VIEW_TRIP
    "Controleer de SD-kaart",  // S_TRIP_CHECK_SD
    "SD-kaart erin en herstart",  // S_TRIP_RESTART
    "Reiskaarten %d/%d",  // S_TRIP_PACKS
    "%s ontbreekt",  // S_TRIP_MISSING
    "%s is te oud",  // S_TRIP_UPDATE
    "Op!",  // S_NONE
    "Vandaag vol",  // S_FRUIT_FULL_FARM
    "STEM",  // S_VZ_TITLE
    "Houd en praat",  // S_VZ_HOLD
    "Loslaten = klaar",  // S_VZ_REC
    "Houd langer vast",  // S_VZ_SHORT
    "Tik om te luisteren",  // S_VZ_TAP
    "Opnieuw",  // S_VZ_AGAIN
    "Stuur",  // S_VZ_SEND
    "Vorig bericht",  // S_VZ_LAST
    "Zet het geluid aan",  // S_VZ_MUTE
    "Microfoon defect",  // S_VZ_NOMIC
    "Stem van %s",  // S_VZ_FROM_FMT
    "Ik: %s",  // S_ME_FMT
    "MIJN NAAM:",  // S_MY_NAME
    "BIJNAAM:",  // S_NICK
    "Klaar! Vrienden zien het",  // S_NAME_SAVED
    "Niet opgeslagen",  // S_NAME_FAIL
    "Speeltijd",  // S_PT_TITLE
    "Kies een oudercode",  // S_PT_CHOOSE
    "Typ nog een keer",  // S_PT_AGAIN
    "Oudercode",  // S_PT_CODE
    "Codes niet gelijk",  // S_PT_MISMATCH
    "Verkeerde code",  // S_PT_WRONG
    "Wacht een minuut",  // S_PT_WAIT
    "Kies een andere code",  // S_PT_OTHER
    "Spelen",  // S_PT_PLAY
    "Rust",  // S_PT_REST
    "Nu rusten",  // S_PT_NOW
    "START",  // S_PT_START
    "UIT",  // S_PT_STOP
    "Code wijzigen",  // S_PT_CHG
    "Timer gestart",  // S_PT_STARTED
    "Timer uit",  // S_PT_STOPPED
    "Code bewaard",  // S_PT_CODE_OK
    "Nog 5 minuten",  // S_PT_WARN5
    "Nog 1 minuut",  // S_PT_WARN1
    "Rusttijd",  // S_PT_REST_TITLE
    "Over %u min terug",  // S_PT_BACK_M_FMT
    "Over %uu %um terug",  // S_PT_BACK_HM_FMT
    "Over %u uur terug",  // S_PT_BACK_H_FMT
    "Weer spelen!",  // S_PT_DONE
    "%uu %um",  // S_PT_HM_FMT
  },
};

// Nombres de medalla en sus tres longitudes [idioma][medalla]. nullptr = ingles.
// Fuera de CJK, solo ASCII (lo comprueba test_i18n.cpp).
static const char *const MED_NAME[LANG_COUNT][MED_COUNT] = {
  { "Lv.10", "Lv.20", "Lv.30", "7 STREAK", "BOND", "TOP FORM", "IN SHAPE",
    "CURED", "SHINY", "LEGEND", "STRONG", "SPEEDY", "30 STREAK", "CHESS WIN", "CHESS RECORD" },
  { "Lv.10", "Lv.20", "Lv.30", "连续7天", "羁绊", "最终形态", "精神饱满",
    "康复", "异色", "传说", "大力士", "飞毛腿", "连续30天", "棋局胜利", "棋艺新高" },
  { "Nv.10", "Nv.20", "Nv.30", "RACHA 7", "VINCULO", "FORMA TOPE", "EN FORMA", "CURADO", "SHINY", "LEYENDA", "FORZUDO", "VELOZ", "RACHA 30", "JAQUE MATE", "NUEVO RECORD" },
  { "Niv.10", "Niv.20", "Niv.30", "SERIE 7", "LIEN", "FORME MAX", "EN FORME", "GUERI", "SHINY", "LEGENDE", "COSTAUD", "RAPIDE", "SERIE 30", "ECHEC ET MAT", "RECORD ECHEC" },
  { "Lv.10", "Lv.20", "Lv.30", "7 SERIE", "BINDUNG", "ENDFORM", "FIT", "GEHEILT", "SHINY", "LEGENDE", "STARK", "FLINK", "30 SERIE", "SCHACHSIEG", "SCHACHREKORD" },
  { "Lv.10", "Lv.20", "Lv.30", "SERIE 7", "LEGAME", "FORMA MAX", "IN FORMA", "GUARITO", "SHINY", "LEGGENDA", "FORTE", "VELOCE", "SERIE 30", "SCACCO MATTO", "NUOVO RECORD" },
  { "Niv.10", "Niv.20", "Niv.30", "SEQ 7", "LACO", "FORMA MAX", "EM FORMA", "CURADO", "SHINY", "LENDA", "FORTE", "VELOZ", "SEQ 30", "XEQUE-MATE", "NOVO RECORDE" },
  { "Lv.10", "Lv.20", "Lv.30", "7にち", "なかよし", "さいしゅう", "げんき", "なおった", "キラキラ", "でんせつ", "パワー", "スピード", "30にち", "チェスでかち", "チェスきろく" },
  { "Lv.10", "Lv.20", "Lv.30", "연속 7일", "유대", "최고 컨디션", "건강함", "완치", "이로치", "전설", "힘장사", "날쌘돌이", "연속 30일", "체스 승리", "체스 신기록" },
  { "Ур.10", "Ур.20", "Ур.30", "7 ДНЕЙ", "ДРУЖБА", "ФИНАЛ. ФОРМА", "В ФОРМЕ", "ЗДОРОВ", "ШАЙНИ", "ЛЕГЕНДА", "СИЛАЧ", "БЫСТРЫЙ", "30 ДНЕЙ", "ШАХ И МАТ", "НОВЫЙ РЕКОРД" },
  { "Lv.10", "Lv.20", "Lv.30", "7 OP RIJ", "BAND", "TOPVORM", "IN VORM", "WEER BETER", "SHINY", "LEGENDE", "STERK", "SNEL", "30 OP RIJ", "SCHAAKWINST", "SCHAAKRECORD" },
};
static const char *const MED_DSC[LANG_COUNT][MED_COUNT] = {
  { "LEVEL 10", "LEVEL 20", "LEVEL 30", "7 DAY STREAK", "MAX BOND", "FINAL FORM", "IN SHAPE",
    "GOT CURED", "SHINY FORM", "LEGENDARY", "STRENGTH 50", "SPEED 50",
    "30DAY STREAK", "WON CHESS", "CHESS RECORD" },
  { "等级 10", "等级 20", "等级 30", "连续 7 天", "羁绊 MAX", "最终进化", "精神饱满",
    "吃药治好病", "异色伙伴", "传说宝可梦", "力量练到 50", "速度练到 50",
    "连续 30 天", "陪伴时下棋赢了", "陪伴时棋艺新高" },
  { "NIVEL 10", "NIVEL 20", "NIVEL 30", "RACHA 7 DIAS", "VINCULO MAX", "FORMA FINAL", "EN FORMA", "SE CURO", "FORMA SHINY", "LEGENDARIO", "FUERZA 50", "RAPIDEZ 50", "RACHA 30DIAS", "GANO PARTIDA", "NUEVO RECORD" },
  { "NIVEAU 10", "NIVEAU 20", "NIVEAU 30", "SERIE 7 JRS", "LIEN MAX", "FORME FINALE", "EN FORME", "A ETE GUERI", "FORME SHINY", "LEGENDAIRE", "FORCE 50", "VITESSE 50", "SERIE 30 JRS", "VICT. ECHECS", "RECORD BATTU" },
  { "LEVEL 10", "LEVEL 20", "LEVEL 30", "7 TAGE SERIE", "MAX BINDUNG", "ENDFORM", "FIT", "GEHEILT", "SHINY-FORM", "LEGENDE", "KRAFT 50", "TEMPO 50", "30TAGE SERIE", "SCHACHSIEG", "SCHACHREKORD" },
  { "LIVELLO 10", "LIVELLO 20", "LIVELLO 30", "SERIE 7 GG", "LEGAME MAX", "FORMA FINALE", "IN FORMA", "E' GUARITO", "FORMA SHINY", "LEGGENDARIO", "FORZA 50", "VELOCITA 50", "SERIE 30 GG", "VITTORIA", "NUOVO RECORD" },
  { "NIVEL 10", "NIVEL 20", "NIVEL 30", "SEQ 7 DIAS", "LACO MAX", "FORMA FINAL", "EM FORMA", "FOI CURADO", "FORMA SHINY", "LENDARIO", "FORCA 50", "VELOC. 50", "SEQ 30 DIAS", "VIT. XADREZ", "NOVO RECORDE" },
  { "レベル 10", "レベル 20", "レベル 30", "7にち れんぞく", "なかよし MAX", "さいしゅうしんか", "げんきいっぱい", "かいふくした", "いろちがい", "でんせつだ！", "ちから 50", "すばやさ 50", "30にち れんぞく", "チェスにかつ", "さいこうきろく" },
  { "레벨 10", "레벨 20", "레벨 30", "연속 7일", "유대감 최대", "최종 진화", "건강함", "약으로 완치", "이로치 포켓몬", "전설 포켓몬", "힘 50", "속도 50", "연속 30일", "체스 승리", "체스 신기록" },
  { "УРОВЕНЬ 10", "УРОВЕНЬ 20", "УРОВЕНЬ 30", "7 ДНЕЙ ПОДРЯД", "ДРУЖБА МАКС", "КОНЕЧНАЯ ФОРМА", "ПОЛОН СИЛ", "ВЫЛЕЧИЛСЯ", "ШАЙНИ-ФОРМА", "ЛЕГЕНДАРНЫЙ", "СИЛА 50", "СКОРОСТЬ 50", "30 ДНЕЙ ПОДРЯД", "ВЫИГРАЛ ПАРТИЮ", "ЛУЧШАЯ ПАРТИЯ" },
  { "LEVEL 10", "LEVEL 20", "LEVEL 30", "7 DAGEN LANG", "BESTE VRIEND", "EINDVORM", "IN VORM", "GENEZEN", "SHINY-VORM", "LEGENDARISCH", "KRACHT 50", "SNELHEID 50", "30 DAGEN", "SCHAAKWINST", "SCHAAKRECORD" },
};

// nullptr = sin traducir: sale el ingles
static inline const char *oIngles(const char *s, const char *en) { return s ? s : en; }

const char *T(StrId id) { return oIngles(STRINGS[gLang][id], STRINGS[LANG_EN][id]); }
const char *medalName(int i)  { return oIngles(MED_NAME[gLang][i], MED_NAME[LANG_EN][i]); }
const char *medalDesc(int i)  { return oIngles(MED_DSC[gLang][i], MED_DSC[LANG_EN][i]); }

// La clave es "lang2" y no "lang": con 9 idiomas el ingles era el 1 y el chino
// el 8. Releer esos numeros con la tabla nueva cambiaria el idioma de golpe.
void loadLang() {
  Preferences p;
  p.begin("tamapoke", true);  // solo lectura
  uint8_t v = p.getUChar("lang2", LANG_DEFAULT);
  p.end();
  gLang = (v < LANG_COUNT) ? (Lang)v : LANG_DEFAULT;
}

void setLang(Lang l) {
  if (l >= LANG_COUNT) return;
  gLang = l;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang2", (uint8_t)l);
  p.end();
}

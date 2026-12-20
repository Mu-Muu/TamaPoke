// Generado por tools/make_places.py: no editar a mano.
#pragma once
#include "sport.h"  // TY_*
#include "travel.h"

#define PLACES_N 76
#define PLACE_FIRST 0  // la primera parada
static const TravelPlace PLACES[PLACES_N] = {
  { "sail_village", "晾帆村", "Sail Village", 1, 0, PLK_TOWN, GR_SHORE, CLI_MILD, WA_SEA, 0, { TY_WATER, TY_FLYING, TY_NORMAL } },  // 0
  { "fish_market", "数鱼镇", "Fish Market", 1, 0, PLK_TOWN, GR_SHORE, CLI_MILD, WA_SEA, 0, { TY_WATER, TY_FIGHTING, TY_NORMAL } },  // 1
  { "conch_town", "螺号镇", "Conch Town", 1, 0, PLK_TOWN, GR_SHORE, CLI_MILD, WA_SEA, 1, { TY_WATER, TY_FAIRY, TY_ROCK } },  // 2
  { "foghorn_town", "雾笛镇", "Foghorn Town", 1, 0, PLK_TOWN, GR_SHORE, CLI_FOGGY, WA_SEA, 0, { TY_GHOST, TY_STEEL, TY_WATER } },  // 3
  { "mitten_isle", "手套岛", "Mitten Isle", 1, 0, PLK_NATURE, GR_SEA, CLI_TROPIC, WA_SEA, 0, { TY_WATER, TY_GRASS, TY_GROUND } },  // 4
  { "skylight_cave", "天窗洞", "Skylight Cave", 1, 0, PLK_NATURE, GR_CAVE, CLI_INDOOR, WA_SEA, 0, { TY_WATER, TY_ROCK, TY_DARK } },  // 5
  { "tide_path", "退潮路", "Tide Path", 1, 0, PLK_NATURE, GR_SHORE, CLI_MILD, WA_SEA, 0, { TY_WATER, TY_POISON, TY_GROUND } },  // 6
  { "riceball_hill", "饭团坡", "Riceball Hill", 1, 0, PLK_NATURE, GR_MEADOW, CLI_MILD, WA_NONE, 0, { TY_GRASS, TY_FLYING, TY_NORMAL } },  // 7
  { "carrot_light", "胡萝卜灯塔", "Carrot Light", 1, 0, PLK_LANDMARK, GR_SEA, CLI_STORMY, WA_SEA, 0, { TY_ELECTRIC, TY_FLYING, TY_WATER } },  // 8
  { "salt_barn", "盐花仓", "Salt Barn", 1, 0, PLK_LANDMARK, GR_SHORE, CLI_DRY, WA_SEA, 0, { TY_GROUND, TY_ROCK, TY_STEEL } },  // 9
  { "tide_clock", "潮水钟", "Tide Clock", 1, 0, PLK_LANDMARK, GR_SHORE, CLI_MILD, WA_SEA, 0, { TY_STEEL, TY_PSYCHIC, TY_WATER } },  // 10
  { "chase_park", "追水公园", "Chase Park", 1, 0, PLK_LANDMARK, GR_MEADOW, CLI_MILD, WA_FOUNTAIN, 1, { TY_WATER, TY_GRASS, TY_FAIRY } },  // 11
  { "oven_hill", "烤饼坡", "Oven Hill", 2, 1, PLK_TOWN, GR_TOWN, CLI_MILD, WA_NONE, 0, { TY_FIRE, TY_NORMAL, TY_GROUND } },  // 12
  { "umbrella_town", "倒伞镇", "Umbrella Town", 2, 1, PLK_TOWN, GR_TOWN, CLI_RAINY, WA_FOUNTAIN, 1, { TY_WATER, TY_BUG, TY_GRASS } },  // 13
  { "hex_town", "六角镇", "Hex Town", 2, 1, PLK_TOWN, GR_TOWN, CLI_MILD, WA_NONE, 0, { TY_BUG, TY_ELECTRIC, TY_GRASS } },  // 14
  { "wheel_town", "车轮镇", "Wheel Town", 2, 1, PLK_TOWN, GR_TOWN, CLI_MILD, WA_FOUNTAIN, 1, { TY_FIGHTING, TY_NORMAL, TY_GROUND } },  // 15
  { "egg_lake", "煎蛋湖", "Egg Lake", 2, 1, PLK_NATURE, GR_MEADOW, CLI_MILD, WA_LAKE, 0, { TY_WATER, TY_GRASS, TY_FAIRY } },  // 16
  { "yawn_woods", "哈欠林", "Yawn Woods", 2, 1, PLK_NATURE, GR_FOREST, CLI_MILD, WA_NONE, 0, { TY_GRASS, TY_BUG, TY_GHOST } },  // 17
  { "quilt_field", "毯子花田", "Quilt Field", 2, 1, PLK_NATURE, GR_MEADOW, CLI_MILD, WA_NONE, 0, { TY_GRASS, TY_BUG, TY_FAIRY } },  // 18
  { "piano_creek", "琴键溪", "Piano Creek", 2, 1, PLK_NATURE, GR_MEADOW, CLI_MILD, WA_RIVER, 0, { TY_WATER, TY_ROCK, TY_PSYCHIC } },  // 19
  { "pumpkin_scale", "南瓜秤", "Pumpkin Scale", 2, 1, PLK_LANDMARK, GR_FARM, CLI_MILD, WA_NONE, 0, { TY_FIGHTING, TY_GRASS, TY_STEEL } },  // 20
  { "jam_pot", "果酱大锅", "Jam Pot", 2, 1, PLK_LANDMARK, GR_FARM, CLI_MILD, WA_NONE, 0, { TY_POISON, TY_FIRE, TY_GRASS } },  // 21
  { "hay_maze", "草垛迷宫", "Hay Maze", 2, 1, PLK_LANDMARK, GR_FARM, CLI_DRY, WA_NONE, 0, { TY_DARK, TY_GROUND, TY_NORMAL } },  // 22
  { "apple_stop", "苹果小站", "Apple Stop", 2, 1, PLK_LANDMARK, GR_FARM, CLI_MILD, WA_NONE, 0, { TY_ELECTRIC, TY_STEEL, TY_GRASS } },  // 23
  { "teapot_town", "茶壶镇", "Teapot Town", 3, 2, PLK_TOWN, GR_TOWN, CLI_FOGGY, WA_FOUNTAIN, 1, { TY_GRASS, TY_WATER, TY_NORMAL } },  // 24
  { "swing_ferry", "秋千渡口", "Swing Ferry", 3, 2, PLK_TOWN, GR_TOWN, CLI_MILD, WA_RIVER, 0, { TY_FIGHTING, TY_WATER, TY_FLYING } },  // 25
  { "arch_village", "淋不湿村", "Arch Village", 3, 2, PLK_TOWN, GR_TOWN, CLI_MILD, WA_FOUNTAIN, 1, { TY_WATER, TY_ROCK, TY_PSYCHIC } },  // 26
  { "creak_town", "吱呀镇", "Creak Town", 3, 2, PLK_TOWN, GR_TOWN, CLI_RAINY, WA_RIVER, 0, { TY_WATER, TY_ELECTRIC, TY_STEEL } },  // 27
  { "button_lake", "纽扣湖", "Button Lake", 3, 2, PLK_NATURE, GR_MEADOW, CLI_FOGGY, WA_LAKE, 0, { TY_WATER, TY_DRAGON, TY_FAIRY } },  // 28
  { "braid_falls", "辫子瀑布", "Braid Falls", 3, 2, PLK_NATURE, GR_MOUNTAIN, CLI_RAINY, WA_FALLS, 0, { TY_WATER, TY_DRAGON, TY_FLYING } },  // 29
  { "drip_cave", "滴答洞", "Drip Cave", 3, 2, PLK_NATURE, GR_CAVE, CLI_INDOOR, WA_CAVE, 0, { TY_ROCK, TY_WATER, TY_GHOST } },  // 30
  { "pencil_woods", "铅笔林", "Pencil Woods", 3, 2, PLK_NATURE, GR_FOREST, CLI_MILD, WA_NONE, 0, { TY_GRASS, TY_BUG, TY_FIGHTING } },  // 31
  { "bell_bridge", "摇铃桥", "Bell Bridge", 3, 2, PLK_LANDMARK, GR_MOUNTAIN, CLI_FOGGY, WA_RIVER, 0, { TY_FLYING, TY_PSYCHIC, TY_FAIRY } },  // 32
  { "book_boat", "书船码头", "Book Boat", 3, 2, PLK_LANDMARK, GR_TOWN, CLI_MILD, WA_RIVER, 0, { TY_PSYCHIC, TY_WATER, TY_NORMAL } },  // 33
  { "abacus_ruins", "算盘遗迹", "Abacus Ruins", 3, 2, PLK_LANDMARK, GR_RUINS, CLI_MILD, WA_NONE, 0, { TY_ROCK, TY_PSYCHIC, TY_GROUND } },  // 34
  { "water_organ", "水风琴", "Water Organ", 3, 2, PLK_LANDMARK, GR_MEADOW, CLI_MILD, WA_FOUNTAIN, 1, { TY_WATER, TY_ELECTRIC, TY_FAIRY } },  // 35
  { "potlid_town", "锅盖镇", "Potlid Town", 4, 3, PLK_TOWN, GR_TOWN, CLI_DRY, WA_NONE, 0, { TY_STEEL, TY_FIRE, TY_FIGHTING } },  // 36
  { "chili_village", "辣椒村", "Chili Village", 4, 3, PLK_TOWN, GR_FARM, CLI_HOT, WA_NONE, 0, { TY_FIRE, TY_GRASS, TY_POISON } },  // 37
  { "warmfoot_town", "暖脚镇", "Warmfoot Town", 4, 3, PLK_TOWN, GR_TOWN, CLI_HOT, WA_SPA, 1, { TY_FIRE, TY_GROUND, TY_FIGHTING } },  // 38
  { "glass_town", "玻璃球镇", "Glass Town", 4, 3, PLK_TOWN, GR_TOWN, CLI_HOT, WA_NONE, 0, { TY_FIRE, TY_FAIRY, TY_ELECTRIC } },  // 39
  { "ring_volcano", "吹圈火山", "Ring Volcano", 4, 3, PLK_NATURE, GR_VOLCANO, CLI_HOT, WA_NONE, 0, { TY_FIRE, TY_DRAGON, TY_ROCK } },  // 40
  { "hop_springs", "蹦蹦谷", "Hop Springs", 4, 3, PLK_NATURE, GR_MOUNTAIN, CLI_HOT, WA_SPA, 0, { TY_WATER, TY_FIRE, TY_POISON } },  // 41
  { "sesame_desert", "芝麻沙漠", "Sesame Desert", 4, 3, PLK_NATURE, GR_DESERT, CLI_DRY, WA_NONE, 0, { TY_GROUND, TY_DARK, TY_ROCK } },  // 42
  { "persimmon_cave", "柿子洞", "Persimmon Cave", 4, 3, PLK_NATURE, GR_CAVE, CLI_INDOOR, WA_NONE, 0, { TY_ROCK, TY_FIRE, TY_DARK } },  // 43
  { "balloon_field", "热气球场", "Balloon Field", 4, 3, PLK_LANDMARK, GR_MEADOW, CLI_MILD, WA_NONE, 0, { TY_FLYING, TY_FIRE, TY_ELECTRIC } },  // 44
  { "steamer_tower", "蒸笼塔", "Steamer Tower", 4, 3, PLK_LANDMARK, GR_MOUNTAIN, CLI_HOT, WA_NONE, 0, { TY_FIRE, TY_FIGHTING, TY_NORMAL } },  // 45
  { "black_hourglass", "黑沙漏", "Black Hourglass", 4, 3, PLK_LANDMARK, GR_MOUNTAIN, CLI_DRY, WA_NONE, 0, { TY_GROUND, TY_PSYCHIC, TY_GHOST } },  // 46
  { "palette_spring", "调色盘泉", "Palette Spring", 4, 3, PLK_LANDMARK, GR_MEADOW, CLI_HOT, WA_SPA, 1, { TY_WATER, TY_POISON, TY_FAIRY } },  // 47
  { "dumpling_town", "汤圆镇", "Dumpling Town", 5, 3, PLK_TOWN, GR_SNOW, CLI_SNOWY, WA_NONE, 0, { TY_ICE, TY_NORMAL, TY_FAIRY } },  // 48
  { "scarf_town", "围巾镇", "Scarf Town", 5, 3, PLK_TOWN, GR_SNOW, CLI_COLD, WA_NONE, 0, { TY_ICE, TY_BUG, TY_NORMAL } },  // 49
  { "slide_town", "滑梯镇", "Slide Town", 5, 3, PLK_TOWN, GR_SNOW, CLI_COLD, WA_NONE, 0, { TY_ICE, TY_FIGHTING, TY_FLYING } },  // 50
  { "iceflower_town", "冰花镇", "Iceflower Town", 5, 3, PLK_TOWN, GR_SNOW, CLI_COLD, WA_FOUNTAIN, 1, { TY_ICE, TY_WATER, TY_FAIRY } },  // 51
  { "pompom_peak", "绒帽雪山", "Pompom Peak", 5, 3, PLK_NATURE, GR_SNOW, CLI_SNOWY, WA_NONE, 0, { TY_ICE, TY_DRAGON, TY_ROCK } },  // 52
  { "icewindow_lake", "冰窗湖", "Icewindow Lake", 5, 3, PLK_NATURE, GR_SNOW, CLI_COLD, WA_LAKE, 0, { TY_ICE, TY_WATER, TY_ELECTRIC } },  // 53
  { "rockcandy_cave", "冰糖洞", "Rockcandy Cave", 5, 3, PLK_NATURE, GR_CAVE, CLI_INDOOR, WA_CAVE, 0, { TY_ICE, TY_ROCK, TY_PSYCHIC } },  // 54
  { "snowhare_plain", "雪兔原", "Snowhare Plain", 5, 3, PLK_NATURE, GR_SNOW, CLI_SNOWY, WA_NONE, 0, { TY_ICE, TY_FAIRY, TY_DARK } },  // 55
  { "snowman_post", "雪人邮局", "Snowman Post", 5, 3, PLK_LANDMARK, GR_SNOW, CLI_COLD, WA_NONE, 0, { TY_NORMAL, TY_FLYING, TY_ICE } },  // 56
  { "spintop_rink", "陀螺冰场", "Spintop Rink", 5, 3, PLK_LANDMARK, GR_SNOW, CLI_COLD, WA_NONE, 0, { TY_ELECTRIC, TY_STEEL, TY_ICE } },  // 57
  { "bear_ruins", "睡熊遗迹", "Bear Ruins", 5, 3, PLK_LANDMARK, GR_RUINS, CLI_COLD, WA_NONE, 0, { TY_GHOST, TY_FIGHTING, TY_ROCK } },  // 58
  { "antler_spring", "鹿角泉", "Antler Spring", 5, 3, PLK_LANDMARK, GR_FOREST, CLI_COLD, WA_FOUNTAIN, 1, { TY_WATER, TY_ICE, TY_GRASS } },  // 59
  { "pomegranate_town", "石榴镇", "Pomegranate Town", 6, 4, PLK_TOWN, GR_DESERT, CLI_DRY, WA_FOUNTAIN, 1, { TY_GRASS, TY_WATER, TY_GROUND } },  // 60
  { "shadow_town", "影子镇", "Shadow Town", 6, 4, PLK_TOWN, GR_DESERT, CLI_HOT, WA_NONE, 0, { TY_DARK, TY_GHOST, TY_NORMAL } },  // 61
  { "scoop_town", "风勺镇", "Scoop Town", 6, 4, PLK_TOWN, GR_DESERT, CLI_HOT, WA_NONE, 0, { TY_FLYING, TY_GROUND, TY_FIGHTING } },  // 62
  { "carpet_town", "地毯镇", "Carpet Town", 6, 4, PLK_TOWN, GR_DESERT, CLI_DRY, WA_FOUNTAIN, 1, { TY_BUG, TY_FAIRY, TY_NORMAL } },  // 63
  { "dusk_town", "天黑镇", "Dusk Town", 6, 4, PLK_TOWN, GR_DESERT, CLI_HOT, WA_NONE, 0, { TY_DARK, TY_ELECTRIC, TY_POISON } },  // 64
  { "wink_lake", "眨眼湖", "Wink Lake", 6, 4, PLK_NATURE, GR_DESERT, CLI_DRY, WA_LAKE, 0, { TY_WATER, TY_GRASS, TY_BUG } },  // 65
  { "comb_dunes", "梳子沙丘", "Comb Dunes", 6, 4, PLK_NATURE, GR_DESERT, CLI_HOT, WA_NONE, 0, { TY_GROUND, TY_FLYING, TY_ROCK } },  // 66
  { "layer_canyon", "千层饼谷", "Layer Canyon", 6, 4, PLK_NATURE, GR_MOUNTAIN, CLI_DRY, WA_RIVER, 0, { TY_ROCK, TY_GROUND, TY_DRAGON } },  // 67
  { "keyhole_rock", "钥匙孔岩", "Keyhole Rock", 6, 4, PLK_NATURE, GR_DESERT, CLI_HOT, WA_NONE, 0, { TY_ROCK, TY_PSYCHIC, TY_STEEL } },  // 68
  { "bluefish_cave", "蓝鱼洞", "Bluefish Cave", 6, 4, PLK_NATURE, GR_CAVE, CLI_INDOOR, WA_CAVE, 0, { TY_WATER, TY_POISON, TY_DARK } },  // 69
  { "flowerhat_woods", "花帽林", "Flowerhat Woods", 6, 4, PLK_NATURE, GR_DESERT, CLI_DRY, WA_NONE, 0, { TY_GRASS, TY_POISON, TY_BUG } },  // 70
  { "stair_well", "楼梯古井", "Stair Well", 6, 4, PLK_LANDMARK, GR_RUINS, CLI_DRY, WA_CAVE, 0, { TY_ROCK, TY_WATER, TY_GHOST } },  // 71
  { "drum_ruins", "石鼓遗迹", "Drum Ruins", 6, 4, PLK_LANDMARK, GR_RUINS, CLI_HOT, WA_NONE, 0, { TY_FIGHTING, TY_ROCK, TY_DRAGON } },  // 72
  { "water_chess", "水棋盘", "Water Chess", 6, 4, PLK_LANDMARK, GR_TOWN, CLI_DRY, WA_FOUNTAIN, 1, { TY_WATER, TY_PSYCHIC, TY_STEEL } },  // 73
  { "starhole_house", "漏星屋", "Starhole House", 6, 4, PLK_LANDMARK, GR_DESERT, CLI_DRY, WA_NONE, 0, { TY_PSYCHIC, TY_GHOST, TY_FAIRY } },  // 74
  { "icehouse_tower", "藏冰塔", "Icehouse Tower", 6, 4, PLK_LANDMARK, GR_DESERT, CLI_HOT, WA_NONE, 0, { TY_ICE, TY_STEEL, TY_GROUND } },  // 75
};

#include "framework.h"
#include "../guest.h"

static uint32_t wall(int hour, int minute = 0) {
  return 21000u * 86400u + hour * 3600u + minute * 60u;
}

TEST(guest, byte_de_estancia_y_reservados) {
  for (uint8_t mode = 0; mode < 3; mode++)
    for (uint8_t kind = 1; kind <= 3; kind++) {
      uint8_t gx = guestGx(kind, mode);
      CHECK_EQ(gx, kind | (mode << 3));
      CHECK_EQ(guestKind(gx | 0x80), kind);
      CHECK_EQ(guestMode(gx | 0x80), mode);
    }
  CHECK_EQ(guestKind(0), GX_NORMAL);
  CHECK_EQ(guestKind(0x80), GX_NORMAL);
  for (int kind = 4; kind <= 7; kind++) CHECK_EQ(guestKind(kind | 0x80), GX_NORMAL);
  CHECK_EQ(guestKind(3 << 3 | GX_GUEST), GX_NORMAL);
  CHECK_EQ(guestKind(0x20 | GX_GUEST), GX_NORMAL);
  CHECK_EQ(guestKind(0x40 | GX_INVITE), GX_NORMAL);
  CHECK_EQ(guestGx(GX_INVITE, 3), GX_NORMAL);
  CHECK_EQ(guestGx(4, GS_WORK), GX_NORMAL);
}

TEST(guest, horas_al_dar_la_vuelta) {
  uint32_t wrap = 65536u * 3600;
  CHECK_EQ(guestHour(wrap - 1), 65535);
  CHECK_EQ(guestHour(wrap), 0);
  CHECK_EQ(guestHourDiff(2, 65534), 4);
  CHECK_EQ(guestHourDiff(65534, 2), -4);
  CHECK_EQ(guestHourToWall(2, wrap - 1), wrap + 7200);
  CHECK_EQ(guestHourToWall(65535, wrap + 100), wrap - 3600);
}

TEST(guest, minutos_para_invitar) {
  CHECK(!guestCanInviteAt(GS_STAY, wall(6,59)));
  CHECK(guestCanInviteAt(GS_STAY, wall(7)));
  CHECK(guestCanInviteAt(GS_STAY, wall(20) + 59));
  CHECK(!guestCanInviteAt(GS_STAY, wall(20,1)));
  CHECK(!guestCanInviteAt(GS_NIGHT, wall(11,59)));
  CHECK(guestCanInviteAt(GS_NIGHT, wall(12)));
  CHECK(guestCanInviteAt(GS_NIGHT, wall(21,30)));
  CHECK(!guestCanInviteAt(GS_NIGHT, wall(21,31)));
  CHECK(!guestCanInviteAt(GS_WORK, wall(5,59)));
  CHECK(guestCanInviteAt(GS_WORK, wall(6)));
  CHECK(guestCanInviteAt(GS_WORK, wall(14)));
  CHECK(!guestCanInviteAt(GS_WORK, wall(14,1)));
}

TEST(guest, hora_limite_y_regreso) {
  CHECK_EQ(guestReplyDeadline(GS_STAY, wall(10)), guestHour(wall(22)));
  CHECK_EQ(guestReplyDeadline(GS_STAY, wall(19,1)), guestHour(wall(32)));
  CHECK_EQ(guestReplyDeadline(GS_NIGHT, wall(17)), guestHour(wall(22)));
  CHECK_EQ(guestReplyDeadline(GS_WORK, wall(7)), guestHour(wall(15)));
  CHECK_EQ(guestEndHour(GS_STAY, wall(10,20)), guestHour(wall(35)));
  CHECK_EQ(guestEndHour(GS_STAY, wall(10)), guestHour(wall(34)));
  CHECK_EQ(guestEndHour(GS_NIGHT, wall(21,59)), guestHour(wall(33)));
  CHECK_EQ(guestEndHour(GS_NIGHT, wall(1)), guestHour(wall(9)));
  CHECK_EQ(guestEndHour(GS_NIGHT, wall(6,59)), guestHour(wall(9)));
  CHECK_EQ(guestEndHour(GS_NIGHT, wall(7)), guestHour(wall(33)));
  CHECK_EQ(guestEndHour(GS_WORK, wall(16,30)), guestHour(wall(19)));
  CHECK_EQ(guestEndHour(GS_WORK, wall(9)), guestHour(wall(17)));
}

TEST(guest, fin_limitado_en_casa) {
  CHECK_EQ(guestClampEnd(guestHour(wall(8)), wall(10)), guestHour(wall(11)));
  CHECK_EQ(guestClampEnd(guestHour(wall(11)), wall(10,45)), guestHour(wall(12)));
  CHECK_EQ(guestClampEnd(guestHour(wall(54)), wall(10,45)), guestHour(wall(36)));
  CHECK_EQ(guestClampEnd(guestHour(wall(16)), wall(10,45)), guestHour(wall(16)));
  CHECK_EQ(guestClampEnd(30, 65535u * 3600), 25);
}

// una respuesta mandada antes del plazo puede llegar despues (con bateria se mira el buzon cada 3 h)
TEST(guest, respuesta_tardia_aun_vale) {
  uint16_t dl = guestReplyDeadline(GS_NIGHT, wall(14));
  CHECK_EQ(dl, guestHour(wall(22)));
  CHECK_EQ(guestGraceEnd(GS_NIGHT, dl, wall(14)), guestHour(wall(33)));  // la vuelta: 9:00 del dia siguiente
  CHECK_EQ(guestGraceEnd(GS_NIGHT, dl, wall(23)), guestHour(wall(33)));
  dl = guestReplyDeadline(GS_WORK, wall(9));
  CHECK_EQ(guestGraceEnd(GS_WORK, dl, wall(9)), guestHour(wall(17)));
  dl = guestReplyDeadline(GS_STAY, wall(10, 20));
  CHECK_EQ(dl, guestHour(wall(23)));
  CHECK_EQ(guestGraceEnd(GS_STAY, dl, wall(10, 20)), guestHour(wall(35)));  // como mucho 12 h
  for (uint8_t mode = 0; mode < 3; mode++) {
    uint32_t sent = wall(mode == GS_NIGHT ? 12 : 7);
    uint16_t d = guestReplyDeadline(mode, sent);
    int16_t extra = guestHourDiff(guestGraceEnd(mode, d, sent), d);
    CHECK(extra >= 2 && extra <= 12);
  }
}

TEST(guest, espera_un_dia_y_corrige_el_reloj) {
  uint32_t last = wall(12);
  CHECK(guestCooldownOver(0, wall(12)));
  CHECK(!guestCooldownOver(last, wall(36) - 1));
  CHECK(guestCooldownOver(last, wall(36)));
  CHECK(!guestFixCooldown(last, wall(11)));
  CHECK(!guestCooldownOver(last, wall(10)));
  CHECK(guestFixCooldown(last, wall(10)));
  CHECK_EQ(last, wall(10));
  CHECK(!guestCooldownOver(last, wall(34) - 1));
  CHECK(guestCooldownOver(last, wall(34)));
}

TEST(guest, solo_un_juego_por_dia) {
  GuestState s;
  CHECK(guestTakePlayDay(s, 65535));
  CHECK(!guestTakePlayDay(s, 65535));
  CHECK(guestTakePlayDay(s, 0));
  CHECK(!guestTakePlayDay(s, 0));
}

TEST(guest, progreso_y_recuerdos_del_viaje) {
  CHECK_EQ(guestWorkProgress(wall(8), wall(16), wall(7)), 0);
  CHECK_EQ(guestWorkProgress(wall(8), wall(16), wall(8)), 0);
  CHECK_EQ(guestWorkProgress(wall(8), wall(16), wall(12)), 500);
  CHECK_EQ(guestWorkProgress(wall(8), wall(16), wall(16)), 1000);
  CHECK_EQ(guestWorkProgress(wall(8), wall(16), wall(20)), 1000);
  CHECK_EQ(guestWorkProgress(wall(8), wall(8), wall(9)), 0);
  for (int day = 0; day < 16; day++) {
    uint32_t start = wall(10) + 86400 * day;
    for (uint8_t mode = 0; mode <= GS_WORK; mode++) {
      uint32_t end = guestHourToWall(guestEndHour(mode, start), start);
      uint16_t n = guestReportNumber(mode, start, end);
      CHECK_EQ(n, guestReportNumber(mode, start, end));
      CHECK_RANGE(n, 1, mode == GS_WORK ? 300 : 12);
    }
  }
}

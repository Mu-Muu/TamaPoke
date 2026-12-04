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

// una ficha guardada con la version 1 (104 bytes) se lee entera: lo nuevo empieza en cero
TEST(guest, ficha_v1_se_migra) {
  GuestState v1;
  v1.version = 1;
  v1.played = 1;
  v1.lastInviteAt = 123456;
  v1.pending.id = 77;
  v1.pending.to = 0x1122334455ull;
  v1.here.on = 1;
  v1.here.dex = 133;
  v1.abroad.on = 1;
  v1.abroad.msgId = 99;
  v1.report.on = 1;
  v1.report.dex = 25;
  v1.report.met = 0xAB;  // en la version 1 era relleno: puede traer cualquier cosa
  uint8_t blob[sizeof(GuestState)];
  memset(blob, 0xCD, sizeof(blob));  // lo de detras no se lee
  memcpy(blob, &v1, GUEST_V1_SIZE);
  GuestState s;
  CHECK(guestLoadBlob(s, blob, GUEST_V1_SIZE));
  CHECK_EQ(s.version, GUEST_VERSION);
  CHECK_EQ(s.played, 1);
  CHECK_EQ(s.lastInviteAt, 123456u);
  CHECK_EQ(s.pending.id, 77u);
  CHECK(s.pending.to == 0x1122334455ull);
  CHECK_EQ(s.here.dex, 133);
  CHECK_EQ(s.abroad.msgId, 99u);
  CHECK_EQ(s.report.dex, 25);
  CHECK_EQ(s.report.met, 1);  // un informe pendiente de antes se cuenta entero
  CHECK_EQ(s.dropped.id, 0u);
  CHECK_EQ(s.lastGuestMsg, 0u);
  CHECK_EQ(s.answeredAt, 0);
  for (int i = 0; i < GUEST_ANSWERED; i++) CHECK_EQ(s.answered[i], 0u);

  v1.report.on = 0;
  memcpy(blob, &v1, GUEST_V1_SIZE);
  CHECK(guestLoadBlob(s, blob, GUEST_V1_SIZE));
  CHECK_EQ(s.report.met, 0);
}

TEST(guest, ficha_rota_o_de_otra_version_no_se_lee) {
  GuestState s, out;
  s.lastInviteAt = 5;
  uint8_t blob[sizeof(GuestState)];
  memcpy(blob, &s, sizeof(s));
  out.lastInviteAt = 42;
  CHECK(!guestLoadBlob(out, nullptr, sizeof(s)));
  CHECK(!guestLoadBlob(out, blob, 0));
  CHECK(!guestLoadBlob(out, blob, 50));
  CHECK(!guestLoadBlob(out, blob, sizeof(s) - 1));
  blob[0] = 1;  // del tamaño nuevo pero dice version 1
  CHECK(!guestLoadBlob(out, blob, sizeof(s)));
  blob[0] = 2;
  CHECK(!guestLoadBlob(out, blob, GUEST_V1_SIZE));  // del tamaño viejo pero dice version 2
  blob[0] = 9;
  CHECK(!guestLoadBlob(out, blob, sizeof(s)));
  CHECK_EQ(out.lastInviteAt, 42u);  // sin tocar
  s.answeredAt = 200;  // estropeado: escribiria fuera
  memcpy(blob, &s, sizeof(s));
  CHECK(guestLoadBlob(out, blob, sizeof(s)));
  CHECK_EQ(out.lastInviteAt, 5u);
  CHECK_EQ(out.answeredAt, 0);
}

// una invitacion ya contestada que vuelve a llegar (reenvio sin acuse) no pregunta otra vez
TEST(guest, invitaciones_contestadas) {
  GuestState s;
  CHECK(!guestWasAnswered(s, 0));
  guestNoteAnswered(s, 0);  // el id 0 no es una invitacion
  CHECK_EQ(s.answeredAt, 0);
  for (uint32_t id = 1; id <= GUEST_ANSWERED; id++) guestNoteAnswered(s, id * 10);
  for (uint32_t id = 1; id <= GUEST_ANSWERED; id++) CHECK(guestWasAnswered(s, id * 10));
  uint8_t at = s.answeredAt;
  guestNoteAnswered(s, 20);  // repetida: no ocupa otro sitio
  CHECK_EQ(s.answeredAt, at);
  guestNoteAnswered(s, 999);  // la mas vieja sale
  CHECK(guestWasAnswered(s, 999));
  CHECK(!guestWasAnswered(s, 10));
  CHECK(guestWasAnswered(s, 20));
  CHECK(!guestWasAnswered(s, 12345));
  s.answeredAt = 77;  // estropeado
  guestNoteAnswered(s, 555);
  CHECK(guestWasAnswered(s, 555));
  CHECK(s.answeredAt < GUEST_ANSWERED);
}

// la ficha de la version 2 se guarda y se lee tal cual (lo nuevo incluido)
TEST(guest, ficha_v2_ida_y_vuelta) {
  GuestState s;
  s.dropped.id = 31;
  s.dropped.to = 0xABCDEFull;
  s.lastGuestMsg = 41;
  s.hereMsg = 59;
  guestNoteAnswered(s, 26);
  s.report.on = 1;
  s.report.met = 0;
  uint8_t blob[sizeof(GuestState)];
  memcpy(blob, &s, sizeof(s));
  GuestState out;
  CHECK(guestLoadBlob(out, blob, sizeof(s)));
  CHECK_EQ(out.dropped.id, 31u);
  CHECK(out.dropped.to == 0xABCDEFull);
  CHECK_EQ(out.lastGuestMsg, 41u);
  CHECK_EQ(out.hereMsg, 59u);
  CHECK(guestWasAnswered(out, 26));
  CHECK_EQ(out.report.on, 1);
  CHECK_EQ(out.report.met, 0);
}

#pragma once
#include <stddef.h>
#include <stdint.h>

enum : uint8_t { GX_NORMAL, GX_INVITE, GX_GUEST, GX_DECLINE };
enum : uint8_t { GS_STAY, GS_NIGHT, GS_WORK };
enum : uint8_t { GUEST_VERSION = 2 };

struct GuestPending {
  uint64_t to = 0;
  uint32_t id = 0;
  uint16_t deadline = 0;
  uint8_t mode = 0;
  uint8_t late = 0;  // paso la hora de contestar: aun vale una respuesta que tarda en llegar
};

struct GuestHere {
  uint64_t from = 0;
  uint32_t inviteId = 0, since = 0;
  int16_t dex = 0;
  uint16_t level = 0, end = 0;
  uint8_t on = 0, shiny = 0, mode = 0, greeted = 0;
};

struct GuestAbroad {
  uint64_t host = 0;
  uint32_t msgId = 0, start = 0;
  int16_t dex = 0;
  uint16_t end = 0;
  uint8_t on = 0, shiny = 0, mode = 0, arrived = 0, needSwap = 0;
  uint8_t fromFarm = 0;  // salio de la granja: el compañero de la misma especie sigue en casa
};

struct GuestReport {
  uint32_t start = 0, end = 0;  // segundos de pared
  int16_t dex = 0;
  uint8_t on = 0, shiny = 0, mode = 0;
  uint8_t met = 0;  // el anfitrion lo recibio (su acuse llego): si no, al volver no cuenta lo que hizo alli
};

#define GUEST_ANSWERED 4

struct GuestState {
  uint8_t version = GUEST_VERSION, played = 0;
  uint16_t playDay = 0;
  uint32_t lastInviteAt = 0;
  GuestPending pending;
  GuestHere here;
  GuestAbroad abroad;
  GuestReport report;
  // version 2 (detras de lo de la 1: una ficha de la 1 se lee entera y esto empieza en cero)
  GuestPending dropped;      // la ultima invitacion dada por perdida: su "voy" aun vale si llega tarde
  uint32_t lastGuestMsg = 0; // el ultimo "voy" que mande: si su rechazo llega ya de vuelta, se tira
  uint32_t answered[GUEST_ANSWERED] = {};  // invitaciones ya contestadas: si se reenvian, fuera
  uint8_t answeredAt = 0;
  uint32_t hereMsg = 0;      // el "voy" del que esta aqui: si llega otra vez (sin acuse), se tira, no se devuelve
};

#define GUEST_V1_SIZE 104  // sizeof(GuestState) en la version 1
static_assert(offsetof(GuestState, dropped) == GUEST_V1_SIZE, "la version 2 va detras de la 1");

uint8_t guestGx(uint8_t kind, uint8_t mode);
uint8_t guestKind(uint8_t gx);
uint8_t guestMode(uint8_t gx);
uint16_t guestHour(uint32_t wall);
int16_t guestHourDiff(uint16_t a, uint16_t b);
uint32_t guestHourToWall(uint16_t hour, uint32_t nowWall);
bool guestCanInviteAt(uint8_t mode, uint32_t wall);
uint16_t guestReplyDeadline(uint8_t mode, uint32_t wall);
uint16_t guestEndHour(uint8_t mode, uint32_t wall);
// Una respuesta mandada a tiempo puede llegar tarde (con bateria se mira el buzon cada 3 h, y de
// noche nada): se espera hasta la ultima hora a la que podria acabar esa estancia, 12 h como mucho.
uint16_t guestGraceEnd(uint8_t mode, uint16_t deadline, uint32_t nowWall);
uint16_t guestClampEnd(uint16_t end, uint32_t nowWall);
bool guestFixCooldown(uint32_t &lastInviteAt, uint32_t now);
bool guestCooldownOver(uint32_t lastInviteAt, uint32_t now);
bool guestTakePlayDay(GuestState &state, uint16_t dayNow);
// la ficha guardada (NVS): la de esta version o la de la 1 (sus informes ya contados se dan por recibidos)
bool guestLoadBlob(GuestState &out, const uint8_t *blob, size_t n);
void guestNoteAnswered(GuestState &state, uint32_t inviteId);
bool guestWasAnswered(const GuestState &state, uint32_t inviteId);
uint16_t guestWorkProgress(uint32_t startWall, uint32_t endWall, uint32_t nowWall);
uint16_t guestReportNumber(uint8_t mode, uint32_t startWall, uint32_t endWall);

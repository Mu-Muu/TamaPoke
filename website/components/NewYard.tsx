"use client";

// La principal: el patio (con los amigos, los huevos y los viajes), con capturas de la placa
import { asset, shotDir } from "@/lib/asset";
import type { Key } from "@/lib/dict";
import { useSite, useT } from "@/lib/state";

const SHOTS = ["yard_eggs", "hatch", "hatch_play", "travel_arrive", "travel_map", "friends_garden"] as const;

export default function NewYard() {
  const t = useT();
  const { lang } = useSite();
  return (
    <section id="new" className="py-24 text-ink" style={{ background: "var(--color-cblue)" }}>
      <div className="mx-auto max-w-6xl px-4">
        <div data-reveal>
          <p className="kicker mb-3">{t("new_kicker")}</p>
          <h2 className="text-4xl font-extrabold tracking-tight md:text-5xl">{t("new_title")}</h2>
          <p className="mt-5 max-w-2xl text-lg">{t("new_lead")}</p>
        </div>
        <div className="mt-12 grid grid-cols-1 justify-items-center gap-8 sm:grid-cols-2 lg:grid-cols-3" data-reveal>
          {SHOTS.map((name) => (
            <figure key={name} className="text-center">
              <div className="case aspect-square w-[min(76vw,280px)]">
                <div className="screen">
                  {/* eslint-disable-next-line @next/next/no-img-element */}
                  <img src={asset(`/shots/${shotDir(lang)}/${name}.webp`)} alt={t(`new_${name}` as Key)} className="h-full w-full" loading="lazy" />
                </div>
              </div>
              <figcaption className="mt-4 font-bold">{t(`new_${name}` as Key)}</figcaption>
            </figure>
          ))}
        </div>
      </div>
    </section>
  );
}

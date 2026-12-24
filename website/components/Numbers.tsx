"use client";

// Lo que hay dentro, en numeros. Salen de contar los ficheros (mons/*.bin, places.csv, gyms_data.json,
// i18n.h, test/): si cambian, cambiarlos aqui y en los README
import type { Key } from "@/lib/dict";
import { useSite, useT } from "@/lib/state";

const NUMS = [
  ["mons", 1025, "--color-cyellow"],
  ["frames", 97162, "--color-cpink"],
  ["places", 201, "--color-cblue"],
  ["gyms", 72, "--color-cgreen"],
  ["langs", 11, "--color-clav"],
  ["tests", 1204, "--color-paper"],
] as const;

export default function Numbers() {
  const t = useT();
  const { lang } = useSite();
  return (
    <section id="numbers" className="bg-cream py-20 text-ink">
      <div className="mx-auto max-w-6xl px-4">
        <div data-reveal>
          <p className="kicker mb-3 text-hint">{t("num_kicker")}</p>
          <h2 className="text-4xl font-extrabold tracking-tight md:text-5xl">{t("num_title")}</h2>
          <p className="mt-5 max-w-2xl text-lg text-ink2">{t("num_lead")}</p>
        </div>
        <ul className="mt-10 grid gap-5 sm:grid-cols-2 lg:grid-cols-3" data-reveal>
          {NUMS.map(([id, n, color]) => (
            <li key={id} className="block-card p-6" style={{ background: `var(${color})` }}>
              <p className="text-5xl font-extrabold tracking-tight tabular-nums md:text-6xl">{n.toLocaleString(lang)}</p>
              <p className="mt-2 text-lg font-bold">{t(`num_${id}` as Key)}</p>
              <p className="mt-2 text-ink2">{t(`num_${id}_more` as Key)}</p>
            </li>
          ))}
        </ul>
      </div>
    </section>
  );
}

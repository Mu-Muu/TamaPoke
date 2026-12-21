"use client";

// Site-wide state: the language, the friend hatched at the top of the page and
// the candy bought in the chess section (fed to the friend in the care demo).
import { createContext, useCallback, useContext, useEffect, useMemo, useState, type ReactNode } from "react";
import { dict, isLang, type Key, type Lang, type StarterId } from "./dict";

// a text the site writes in English and Chinese; the other languages look it up by its English
export type Txt = { en: string; zh: string };
// lib/l10n/<lang>.json: the dictionary by key, and every other text (and Pokémon name) by its English
type Table = { dict: Partial<Record<Key, string>>; text: Record<string, string> };

type State = {
  lang: Lang;
  setLang: (l: Lang) => void;
  table?: Table; // the picked language's translations, once loaded (not for English or Chinese)
  starter: StarterId;
  hatched: boolean;
  hatch: (s: StarterId) => void;
  candy: number;
  setCandy: (n: number | ((c: number) => number)) => void;
};

const Ctx = createContext<State | null>(null);

// The address (?lang=fr), then the language the visitor picked before, then the
// browser's own languages; English when none of them is one of the board's eleven.
function detectLang(): Lang {
  const q = /[?&]lang=([a-z]{2})\b/.exec(window.location.search);
  if (q && isLang(q[1])) return q[1];
  try {
    const saved = window.localStorage.getItem("tp-lang");
    if (saved && isLang(saved)) return saved;
  } catch {
    /* storage blocked */
  }
  for (const n of navigator.languages ?? [navigator.language]) {
    const l = n.slice(0, 2).toLowerCase();
    if (isLang(l)) return l;
  }
  return "en";
}

export function SiteProvider({ children }: { children: ReactNode }) {
  const [lang, setLangState] = useState<Lang>("en");
  const [starter, setStarter] = useState<StarterId>("bulbasaur");
  const [hatched, setHatched] = useState(false);
  const [candy, setCandy] = useState(0);
  const [tables, setTables] = useState<Partial<Record<Lang, Table>>>({});

  useEffect(() => {
    setLangState(detectLang());
  }, []);

  useEffect(() => {
    document.documentElement.lang = lang === "zh" ? "zh-CN" : lang;
    if (lang === "en" || lang === "zh" || tables[lang]) return;
    import(`./l10n/${lang}.json`).then((m) => setTables((t) => ({ ...t, [lang]: m.default as Table })));
  }, [lang, tables]);

  const setLang = useCallback((l: Lang) => {
    setLangState(l);
    try {
      window.localStorage.setItem("tp-lang", l);
    } catch {
      /* ignore */
    }
  }, []);

  const hatch = useCallback((s: StarterId) => {
    setStarter(s);
    setHatched(true);
  }, []);

  const value = useMemo(
    () => ({ lang, setLang, table: tables[lang], starter, hatched, hatch, candy, setCandy }),
    [lang, setLang, tables, starter, hatched, hatch, candy],
  );
  return <Ctx.Provider value={value}>{children}</Ctx.Provider>;
}

export function useSite() {
  const s = useContext(Ctx);
  if (!s) throw new Error("useSite outside SiteProvider");
  return s;
}

// until a language's file has loaded, its texts show in English
export function useT() {
  const { lang, table } = useSite();
  return useCallback(
    (k: Key, vars?: Record<string, string | number>) => {
      let s = (lang === "en" || lang === "zh" ? dict[lang][k] : table?.dict[k]) ?? dict.en[k];
      if (vars) for (const [n, v] of Object.entries(vars)) s = s.replace(`{${n}}`, String(v));
      return s;
    },
    [lang, table],
  );
}

export function useTx() {
  const { lang, table } = useSite();
  return useCallback((o: Txt) => (lang === "en" || lang === "zh" ? o[lang] : (table?.text[o.en] ?? o.en)), [lang, table]);
}

"use client";

/**
 * الجزائر — عالم مفتوح 3D · DZ World
 * The world lives in /public/dz-world/ (pure Three.js, vendored locally, zero network).
 * This page mounts it full-screen with a graceful fallback link to open it standalone.
 */
import { useRef } from "react";
import Link from "next/link";
import { Download, ExternalLink, Gamepad2, Maximize2, RotateCcw, ShieldCheck } from "lucide-react";

export default function WorldPage() {
  const boxRef = useRef<HTMLDivElement>(null);
  const frameRef = useRef<HTMLIFrameElement>(null);

  return (
    <div className="flex h-full min-h-0 w-full min-w-0 flex-col gap-2 bg-[#070d18] px-2 py-2 sm:gap-3 sm:px-4 sm:py-3">
      <header className="flex min-w-0 shrink-0 items-center justify-between gap-2">
        <h1 className="flex min-w-0 items-center gap-2 text-base font-black text-white sm:text-xl">
          <span className="grid h-8 w-8 shrink-0 place-items-center rounded-xl bg-gradient-to-br from-[#f0b429] to-[#d97757] text-[#1b1205]">
            <Gamepad2 className="h-4 w-4" />
          </span>
          <span className="truncate">
            الجزائر <span className="gold-text">عالم مفتوح 3D</span>
          </span>
        </h1>
        <div className="flex shrink-0 items-center gap-1.5">
          <span className="hidden items-center gap-1 rounded-xl border border-emerald-400/25 bg-emerald-500/10 px-2.5 py-1.5 text-[11px] font-semibold text-emerald-200 sm:flex">
            <ShieldCheck className="h-3.5 w-3.5" /> يعمل دون إنترنت
          </span>
          <a
            href="https://github.com/bezzagabdou-source/Absorbs/releases/download/dz-world-3d-v1/DZ-World-3D.apk"
            className="flex h-9 items-center gap-1.5 rounded-xl border border-emerald-400/35 bg-emerald-500/15 px-2.5 text-[11px] font-bold text-emerald-100 transition hover:bg-emerald-500/25 active:scale-95"
            aria-label="تحميل تطبيق أندرويد APK"
            title="تحميل تطبيق أندرويد APK — 333KB"
          >
            <Download className="h-4 w-4" />
            <span className="hidden sm:inline">APK</span>
          </a>
          <Link
            href="/dz-world/index.html"
            target="_blank"
            className="grid h-9 w-9 place-items-center rounded-xl border border-white/15 bg-white/5 text-slate-200 transition hover:bg-white/10 active:scale-90"
            aria-label="فتح في نافذة مستقلة"
            title="فتح في نافذة مستقلة"
          >
            <ExternalLink className="h-4 w-4" />
          </Link>
          <button
            type="button"
            aria-label="إعادة تحميل العالم"
            title="إعادة التحميل"
            onClick={() => {
              const f = frameRef.current;
              if (f) f.src = `/dz-world/index.html?r=${Date.now()}`;
            }}
            className="grid h-9 w-9 place-items-center rounded-xl border border-white/15 bg-white/5 text-slate-200 transition hover:bg-white/10 active:scale-90"
          >
            <RotateCcw className="h-4 w-4" />
          </button>
          <button
            type="button"
            aria-label="ملء الشاشة"
            title="ملء الشاشة"
            onClick={() => void boxRef.current?.requestFullscreen?.().catch(() => undefined)}
            className="grid h-9 w-9 place-items-center rounded-xl border border-white/15 bg-white/5 text-slate-200 transition hover:bg-white/10 active:scale-90"
          >
            <Maximize2 className="h-4 w-4" />
          </button>
        </div>
      </header>

      <div
        ref={boxRef}
        className="relative min-h-0 w-full flex-1 overflow-hidden rounded-2xl border border-[#f0b429]/25 bg-[#0b1220] shadow-[0_30px_80px_-40px_rgba(240,180,41,0.55)] sm:rounded-3xl"
      >
        <iframe
          ref={frameRef}
          title="الجزائر — عالم مفتوح 3D"
          src="/dz-world/index.html"
          allow="fullscreen; autoplay; gamepad"
          className="absolute inset-0 h-full w-full border-0 bg-[#0b1220]"
        />
      </div>
    </div>
  );
}

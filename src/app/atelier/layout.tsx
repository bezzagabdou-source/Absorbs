import type { Metadata } from "next";

export const metadata: Metadata = {
  title: "ATELIER · المختبر الحيّ — جرّب الوكيل بلا حساب",
  description:
    "جرّب وكيل NEXUS ATELIER مباشرة: مصنع ألعاب HTML قابلة للعب، بناء مواقع كاملة، تحليل كود أمني، رسوم بيانية، وفك أي أرشيف. 114 مهارة و28 أداة تنفيذ حقيقية.",
  keywords: [
    "AI agent", "وكيل ذكاء اصطناعي", "game builder", "مصنع الألعاب",
    "ATELIER", "Nexus", "build websites with AI", "تحليل كود",
  ],
  alternates: { canonical: "/atelier" },
  openGraph: {
    title: "ATELIER · جرّب الوكيل الخارق بلا حساب",
    description: "114 مهارة · 28 أداة · ألعاب ومواقع وأرشيف — كل شيء يعمل فورًا.",
    type: "website",
  },
};

export default function AtelierPublicLayout({ children }: { children: React.ReactNode }) {
  return children;
}

import type { Metadata } from "next";
import { AtelierStudio } from "@/components/atelier/atelier-studio";

export const metadata: Metadata = {
  title: "ATELIER · الوكيل الخارق",
  description:
    "وكيل ذكاء اصطناعي متعدد المهام: بحث ويب حي، 114 مهارة، 28 أداة تنفيذ، فك أي أرشيف حتى 300MB، بناء ألعاب ومواقع، فحص الجودة، وحزم تسليم.",
  robots: { index: false, follow: false },
};

export default function AtelierPage() {
  return <AtelierStudio />;
}

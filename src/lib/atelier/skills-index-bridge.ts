/**
 * ATELIER · جسر فهرس المهارات
 * ملاحظة معمارية: skills-data.ts يبقى نقيًا بالكامل (لا imports مطلقًا) لأنه
 * يُستورد من مكونات العميل. هذا الجسر يجمع كل شيء في مكان واحد ويضيف
 * فحصًا آمنًا للمعرّفات قبل الاستخدام في البرومبت.
 */
export {
  SKILLS,
  SKILLS_BY_ID,
  SKILL_COUNT,
  skillById,
  groupedSkills,
  skillsOfCat,
  suggestSkills,
  skillsPromptBlock,
  skillSummary,
  categoryById,
} from "./skills-data";

import { SKILLS_BY_ID as MAP } from "./skills-data";

/** يعيد المهارة فقط إن كان المعرّف موجودًا — بلا رمي. */
export function syntaxSafeSkillLookup(id: string): boolean {
  return MAP.has(id);
}

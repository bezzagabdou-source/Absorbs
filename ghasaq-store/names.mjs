/** car id in ../ghasaq → [id, name] in this edition. Traffic has no visible name */
export const NAMES = {
  hatch: ['hatch', 'KESTREL RS'], golf8: ['g8', 'GHASAQ G8'], golf2: ['g2', 'GHASAQ G2'], r208: ['sahel', 'SAHEL ONE'], leon: ['barq', 'BARQ S'], gt86: ['kaze', 'KAZE R'],
  m3e30: ['tell30', 'TELL 30'], e190: ['nour', 'NOUR 90'], m3e46: ['tell46', 'TELL 46'], challenger: ['raad', 'RAAD V8'], prado: ['hoggar', 'HOGGAR 250'], r34: ['shihab', 'SHIHAB R'],
  p911: ['saqr_rs', 'SAQR RS'], p930: ['saqr_t', 'SAQR T'], gwag: ['qalaa', 'QALAA 63'], z: ['najm', 'NAJM 7'], m4: ['tell4', 'TELL 4'], cyber: ['sarab', 'SARAB X'],
  countach: ['nimr', 'NIMR 80'], revuelto: ['fahd', 'FAHD V12'], chiron: ['zilzal', 'ZILZAL 16'], t_logan: ['t_sahra', ''], t_octavia: ['t_wadi', ''], t_passat: ['t_rimal', ''],
};
/** none of these may be left anywhere in the published files */
export const FORBIDDEN = /volkswagen|\bvw\b|golf|\bgti\b|peugeot|\bseat leon|\bleon\b|cupra|toyota|gt86|\bbmw\b|\bm3e|['"\/-]m4['".]|m4 comp|mercedes|\be190\b|gwag|dodge|challenger|hellcat|prado|nissan|skyline(?!\()|\br34\b|gt-r|porsche|\bp9(11|30)\b|\b911\b|\b930\b|lamborghini|countach|revuelto|bugatti|chiron|tesla|cyber|renault|logan|skoda|octavia|passat|\br208\b/i;

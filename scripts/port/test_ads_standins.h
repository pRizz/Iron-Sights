/* Included by test_ads.c: functions of files it does not compile, which the
 * options it does compile call. */
const char *portEnhancedFontsValueText(const char *text) { return text; }   /* port_enhanced_fonts.c */
/* port_mpcheats.c: the match's session cheats, none of which an ADS row is */
s32 portMpCheatOptionGet(const char *key, s32 *out) { (void) key; (void) out; return 0; }
s32 portMpCheatOptionSet(const char *key, s32 v) { (void) key; (void) v; return 0; }

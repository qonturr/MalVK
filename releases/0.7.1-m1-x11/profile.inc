#include <strings.h>
#include <string.h>
#include <stdint.h>
struct mv_policy {
   const char *game;
   const char *profile;
   int reserve;
};
static struct mv_policy
mv_pick_policy(const char *app, uint64_t ram)
{
   const char *base = app ? app : "";
   for (const char *p = base; *p; ++p)
      if (*p == '/' || *p == '\\')
         base = p + 1;
   static const struct { const char *exe, *tag; } names[] = {
      {"isaac-ng", "isaac"}, {"The Binding of Isaac: Rebirth", "isaac"},
      {"The Binding of Isaac: Repentance+", "isaac"},
      {"deadcells", "dead-cells"}, {"deadcells_gl", "dead-cells"},
      {"Dead Cells", "dead-cells"}, {"Cult Of The Lamb", "cult"},
      {"PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping", "pukey"},
      {"Content Warning", "content-warning"}, {"Sipho", "sipho"}, {"NecroDancer", "necro"},
      {"BrickRigsSteam-Win64-Shipping", "brick-rigs"}, {"BrickRigs-Win64-Shipping", "brick-rigs"},
   };
   size_t n = strlen(base);
   if (n >= 4 && !strcasecmp(base + n - 4, ".exe"))
      n -= 4;
   const char *tag = "unknown";
   for (unsigned i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
      if (strlen(names[i].exe) == n && !strncasecmp(base, names[i].exe, n)) {
         tag = names[i].tag;
         break;
      }
   if (!strcmp(tag, "isaac"))
      return (struct mv_policy){tag, "low-memory", 512};
   if (ram && ram <= (6ull << 30))
      return (struct mv_policy){tag, "low-memory", 384};
   return (struct mv_policy){tag, "balanced", ram && ram <= (8ull << 30) ? 256 : 0};
}
#include <stdio.h>
static struct mv_policy
mv_detect_policy(const char *app, uint64_t ram)
{
   struct mv_policy policy = mv_pick_policy(app, ram);
   if (strcmp(policy.game, "unknown"))
      return policy;
   /* Some Wine clients pass a generic Vulkan name. Only inspect the
    * first two complete arguments locally, never log paths or arguments. */
   FILE *f = fopen("/proc/self/cmdline", "re");
   if (!f)
      return policy;
   char args[4096];
   size_t n = fread(args, 1, sizeof(args), f);
   fclose(f);
   const char *s = args;
   for (int i = 0; i < 2 && s < args+n; ++i) {
      const char *end = memchr(s, 0, args+n-s);
      if (!end)
         break;
      if (end-s >= 4 && !strcasecmp(end-4, ".exe")) {
         struct mv_policy alt = mv_pick_policy(s, ram);
         if (strcmp(alt.game, "unknown"))
            return alt;
      }
      s = end+1;
   }
   return policy;
}

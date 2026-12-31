#!/usr/bin/env python3
"""ROM-free tests for option_owners.py."""
import unittest

import option_owners as owners

JOY = '''
s32 portJoyPortSetOption(const char *key, const char *value)
{
    if (portThingOptionSet(key, atoi(value))) return 1;
    if (strcmp(key, "dual_ads") == 0) { return 1; }
    return 0;
}
'''
THING = 's32 portThingOptionSet(const char *key, s32 v)\n{\n    return strcmp(key, "thing") == 0;\n}\n'
INPUT = 's32 portInputSetOption(const char *key, const char *v)\n{\n    return strcmp(key, "mouse") == 0;\n}\n'
OPTIONS = '    TOGGLE("thing", "[display]", "Thing\\n", X),\n    TOGGLE("other", "[display]", "Other\\n", X),\n'


def files(table='', body=''):
    video = ('static x s_VideoIntOpts[] = {\n    { "vsync", &s_CfgVsync, VO_INT, 1 },\n' + table + '};\n'
             'static s32 videoSetDisplayOption(const char *key, const char *value)\n{\n' + body + '    return 0;\n}\n')
    return {'video.c': video, 'input_options.c': INPUT, 'joy_port.c': JOY, 'thing.c': THING, 'port_options.c': OPTIONS}


class OwnersTest(unittest.TestCase):
    def shared(self, **changes):
        return owners.shared_keys(owners.owners(files(**changes)))

    def test_separate_keys_pass(self):
        self.assertEqual(self.shared(), [])

    def test_a_table_row_that_takes_a_module_key_fails(self):
        self.assertIn('thing: video.c answers it before thing.c',
                      self.shared(table='    { "thing", &s_CfgThing, VO_BOOL, 1 },\n')[0])

    def test_a_comparison_that_takes_a_key_fails(self):
        taken = self.shared(body='    if (SDL_strcasecmp(key, "dual_ads") == 0) { return 1; }\n')
        self.assertIn('dual_ads: video.c answers it before joy_port.c', taken[0])

    def test_a_value_read_back_from_its_owner_is_not_a_second_owner(self):
        found = files(table='    { "other", &s_CfgOther, VO_BOOL, 1 },\n')
        found['thing.c'] += 'void f(void)\n{\n    g(raOption("other", &row));\n}\n'
        self.assertEqual(owners.shared_keys(owners.owners(found)), [])
        found['thing.c'] += 'static const char *own = "other";\n'
        self.assertEqual(len(owners.shared_keys(owners.owners(found))), 1)

    def test_code_for_the_other_renderer_is_left_out(self):
        gpu = ('#ifdef GE_GPU\n    if (SDL_strcasecmp(key, "thing") == 0)\n    {\n#ifndef GE_XBOX\n        f();\n'
               '#endif\n        return 1;\n    }\n#endif\n')
        self.assertEqual(self.shared(body=gpu), [])
        after = gpu + '    if (SDL_strcasecmp(key, "thing") == 0) { return 1; }\n'
        self.assertEqual(len(self.shared(body=after)), 1)


if __name__ == '__main__':
    unittest.main()

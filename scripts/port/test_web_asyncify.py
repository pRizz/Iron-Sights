#!/usr/bin/env python3
"""web_asyncify.py: a pause under a pointer call is found in the disassembly and in recorded stacks (FORK-130)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import web_asyncify  # noqa: E402

# main runs the frame loop, which waits for a message (the pump pauses) and
# swaps (a pause of its own). `handler` and `"draw(int)"` are in the table;
# only the handler can reach a pause, through a ROM read's receive.
WAT = '''(module
 (import "env" "emscripten_sleep" (func $emscripten_sleep (param i32)))
 (import "env" "__asyncjs__paceSleep" (func $paceSleep (param f64)))
 (import "env" "glDrawArrays" (func $glDrawArrays (param i32)))
 (table $0 3 3 funcref)
 (elem $0 (i32.const 1) $handler $"draw(int)")
 (func $pump
  (call $emscripten_sleep (i32.const 0))
  (call $paceSleep (f64.const 1))
 )
 (func $receive
  (call $pump)
 )
 (func $romCopy
  (call $receive)
 )
 (func $handler
  (call $romCopy)
 )
 (func $"draw(int)" (param $0 i32)
  (call $glDrawArrays (local.get $0))
 )
 (func $loop
  (call $receive)
  (call $emscripten_sleep (i32.const 0))
  (call_indirect (type $0) (i32.const 2))
 )
 (func $main
  (call $loop)
 )
)
'''.splitlines(keepends=True)


def runtime():
    return web_asyncify.Runtime(WAT)


class WebAsyncify(unittest.TestCase):
    def test_the_graph_is_read_with_quoted_names_and_the_table(self):
        found = runtime()
        self.assertEqual(found.pauses, {'emscripten_sleep', 'paceSleep'})
        self.assertEqual(found.table, {'handler', 'draw(int)'})
        self.assertEqual(found.reaching, {'pump', 'receive', 'romCopy', 'handler', 'loop', 'main'})
        self.assertEqual(found.calls['draw(int)'], {'glDrawArrays'})

    def test_a_pointer_called_function_that_can_pause_needs_its_review(self):
        found = runtime()
        self.assertEqual(found.pointer_called(), ['handler'])
        self.assertEqual(found.chain('handler'), ['handler', 'romCopy', 'receive', 'pump', 'emscripten_sleep'])
        self.assertEqual(found.waits('handler'), ['romCopy > receive'])
        wrong = web_asyncify.check_problems(found, {})
        self.assertEqual(len(wrong), 1)
        self.assertIn('handler is called through a pointer', wrong[0])
        self.assertIn('romCopy > receive', wrong[0])

    def test_a_reviewed_function_passes_until_its_waits_change(self):
        found = runtime()
        self.assertEqual(web_asyncify.check_problems(found, {'handler': ('romCopy > receive', 'reply first')}), [])
        wrong = web_asyncify.check_problems(found, {'handler': ('romWrite > receive', 'reply first')})
        self.assertEqual(len(wrong), 1)
        self.assertIn('reviewed with other waits', wrong[0])

    def test_a_function_that_pauses_itself_is_its_own_wait(self):
        self.assertEqual(runtime().waits('loop'), ['loop'])

    def test_the_glue_names_more_pausing_imports(self):
        found = web_asyncify.Runtime(WAT, '_glDrawArrays.isAsync = true;\n')
        self.assertIn('glDrawArrays', found.pauses)
        self.assertEqual(found.pointer_called(), ['draw(int)', 'handler'])

    def test_a_runtime_without_pauses_is_refused(self):
        wrong = web_asyncify.check_problems(web_asyncify.Runtime([' (func $main\n', ' )\n']), {})
        self.assertIn('imports nothing that pauses', wrong[0])

    def test_recorded_stacks_of_direct_calls_pass(self):
        found = runtime()
        self.assertEqual(web_asyncify.stack_problems(found, ['pump < receive < loop < main', 'loop < main']), [])

    def test_a_recorded_pause_under_a_pointer_call_fails(self):
        found = runtime()
        wrong = web_asyncify.stack_problems(found, ['pump < receive < romCopy < handler < loop < main'])
        self.assertEqual(wrong, ['loop reached handler through a pointer, in: '
                                 'pump < receive < romCopy < handler < loop < main'])
        self.assertTrue(web_asyncify.stack_problems(found, ['receive < loop < main']))
        self.assertTrue(web_asyncify.stack_problems(found, ['pump < gone < main']))

    def test_the_reviewed_list_wants_three_parts(self):
        folder = Path(tempfile.mkdtemp())
        good = folder/'good.txt'
        good.write_bytes(b'# why\n\nhandler | romCopy > receive | the reply is posted first\n')
        self.assertEqual(web_asyncify.reviewed(good), {'handler': ('romCopy > receive', 'the reply is posted first')})
        bad = folder/'bad.txt'
        bad.write_bytes(b'handler | the reply is posted first\n')
        with self.assertRaises(SystemExit):
            web_asyncify.reviewed(bad)

    def test_the_committed_list_parses(self):
        self.assertTrue(web_asyncify.reviewed())

    def test_a_function_the_link_is_told_never_pauses_is_no_way_to_a_pause(self):
        found = web_asyncify.Runtime(WAT, '', {'pump'})
        self.assertEqual(found.reaching, {'loop', 'main'})
        self.assertEqual(found.pointer_called(), [])
        self.assertEqual(found.waits('loop'), ['loop'])
        self.assertEqual(web_asyncify.check_problems(found, {}), [])

    def test_a_removed_function_must_be_there_and_call_a_pause(self):
        wrong = web_asyncify.check_problems(web_asyncify.Runtime(WAT, '', {'gone'}), {'handler': ('romCopy > receive', 'x')})
        self.assertEqual(len(wrong), 1)
        self.assertIn('not a function of this runtime', wrong[0])
        wrong = web_asyncify.check_problems(web_asyncify.Runtime(WAT, '', {'receive'}), {})
        self.assertEqual(len(wrong), 1)
        self.assertIn('calls no pause itself', wrong[0])

    def test_the_removed_list_wants_two_parts_and_no_semicolon(self):
        folder = Path(tempfile.mkdtemp())
        good = folder/'good.txt'
        good.write_bytes(b'# why\n\npump | its pause is switched off\n')
        self.assertEqual(web_asyncify.removed(good), {'pump': 'its pause is switched off'})
        for text in (b'pump\n', b'pump | off; always\n', b'draw(int) | off\n'):
            bad = folder/'bad.txt'
            bad.write_bytes(text)
            with self.assertRaises(SystemExit):
                web_asyncify.removed(bad)

    def test_the_committed_removed_list_parses(self):
        self.assertTrue(web_asyncify.removed())


if __name__ == '__main__':
    unittest.main()

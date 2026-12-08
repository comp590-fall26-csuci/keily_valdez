using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;
using NUnit.Framework;

namespace Guitar.Tests
{
    /// <summary>
    /// The GuitarForm code changed by the newprogressinfo + repeatwork merge.
    /// Those members are private, so they are reached through Priv (reflection).
    /// Mono's WinForms needs an X display; the Makefile runs the tests under xvfb-run.
    /// </summary>
    [TestFixture]
    public class GuitarFormTests
    {
        private GuitarForm form;

        [SetUp]
        public void CreateForm()
        {
            form = new GuitarForm();
            IntPtr handle = form.Handle;    // Invoke() needs a window handle; this test thread owns it
            Assert.AreNotEqual(IntPtr.Zero, handle);

            // The designer checks Shuffle by default; start from no options at all
            Field<ComboBox>("clParams").Text = "";
            Field<ComboBox>("filter").Text = "";
            Field<CheckBox>("shouldShuffle").Checked = false;
            Field<CheckBox>("shouldRunDisabled").Checked = false;
            Field<CheckBox>("failFast").Checked = false;
            Field<NumericUpDown>("repeatCount").Value = 1;
        }

        [TearDown]
        public void DisposeForm()
        {
            form.Dispose();
        }

        private T Field<T>(string name)
        {
            return Priv.Get<T>(form, name);
        }

        private string TextOf(string control)
        {
            return Field<Control>(control).Text;
        }

        private string[] ListedTests()
        {
            ListBox.ObjectCollection items = Field<ListBox>("failureListBox").Items;
            string[] names = new string[items.Count];
            for (int i = 0; i < items.Count; i++)
                names[i] = (string)items[i];
            return names;
        }

        private ProcessStartInfo StartInfo(bool onlyListTests)
        {
            return (ProcessStartInfo)Priv.Call(form, "createTestStartInfo", onlyListTests);
        }

        [Test]
        public void RepeatAndFailFast_AreSentToTheRun_NotToTheListing()
        {
            Field<NumericUpDown>("repeatCount").Value = 3;
            Field<CheckBox>("failFast").Checked = true;

            Assert.AreEqual(" --gtest_list_tests", StartInfo(true).Arguments);
            Assert.AreEqual(" --gtest_repeat=3 --gtest_fail_fast", StartInfo(false).Arguments);
        }

        private const string FakeGtest =
            "#!/bin/sh\n" +
            "# Lists 4 tests (1 disabled) and runs 3 per iteration, honouring --gtest_repeat.\n" +
            "for arg in \"$@\"; do\n" +
            "  if [ \"$arg\" = \"--gtest_list_tests\" ]; then\n" +
            "    printf 'Suite.\\n  Fail\\n  Skip\\n  Pass\\n  DISABLED_Off\\n'\n" +
            "    exit 0\n" +
            "  fi\n" +
            "done\n" +
            "repeat=1\n" +
            "for arg in \"$@\"; do\n" +
            "  case \"$arg\" in --gtest_repeat=*) repeat=\"${arg#--gtest_repeat=}\" ;; esac\n" +
            "done\n" +
            "i=0\n" +
            "while [ \"$i\" -lt \"$repeat\" ]; do\n" +
            "  i=$((i + 1))\n" +
            "  if [ \"$repeat\" -ne 1 ]; then printf '\\nRepeating all tests (iteration %d) . . .\\n\\n' \"$i\"; fi\n" +
            "  printf '[==========] Running 3 tests from 1 test suite.\\n'\n" +
            "  printf '[ RUN      ] Suite.Fail\\nt.cpp:10: error: boom\\n[  FAILED  ] Suite.Fail (0 ms)\\n'\n" +
            "  printf '[ RUN      ] Suite.Skip\\nt.cpp:4: Skipped\\nnot ready yet\\n[  SKIPPED ] Suite.Skip (0 ms)\\n'\n" +
            "  printf '[ RUN      ] Suite.Pass\\n[       OK ] Suite.Pass (0 ms)\\n'\n" +
            "  printf '[==========] 3 tests from 1 test suite ran. (0 ms total)\\n[  PASSED  ] 1 test.\\n'\n" +
            "  printf '\\n  YOU HAVE 1 DISABLED TEST\\n\\n'\n" +
            "done\n" +
            "exit 1\n";

        [Test]
        public void RunAgainstFakeGtest_RepeatedTwice_CountsEveryResult()
        {
            if (!File.Exists("/bin/sh") || !File.Exists("/bin/chmod"))
                Assert.Ignore("needs a POSIX shell");

            string dir = Path.Combine(Path.GetTempPath(), "guitar-tests-" + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(dir);
            try
            {
                string exe = Path.Combine(dir, "fake_gtest");
                File.WriteAllText(exe, FakeGtest);
                ProcessStartInfo chmodInfo = new ProcessStartInfo("/bin/chmod", "+x " + exe);
                chmodInfo.UseShellExecute = false;
                using (Process chmod = Process.Start(chmodInfo))
                    chmod.WaitForExit();

                // What goBtn_Click and the background worker do, run here on the test thread
                Field<ComboBox>("exeFilename").Text = exe;
                Field<NumericUpDown>("repeatCount").Value = 2;
                Priv.Call(form, "cls");
                Priv.Call(form, "calibrateProgressBar", 0, 2);
                int exitCode = (int)Priv.Call(form, "runTests", StartInfo(true), StartInfo(false), 2);
                Priv.Call(form, "showRunSummary", exitCode);

                Assert.AreEqual(1, exitCode);
                Assert.AreEqual("8", TextOf("numTestsLabel"), "4 listed tests x 2 repeats");
                Assert.AreEqual("Done 6 of 8: 2 passed, 2 failed, 2 skipped, 2 disabled. Pass: 50%", TextOf("lineLabel"));
                Assert.AreEqual("2", TextOf("numFailuresLabel"), "skips are listed but not counted as failures");
                Assert.AreEqual(
                    new[] { "Suite.Fail", "[skipped] Suite.Skip", "Suite.Fail", "[skipped] Suite.Skip" },
                    ListedTests());
            }
            finally
            {
                Directory.Delete(dir, true);
            }
        }
    }
}

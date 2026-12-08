using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Configuration;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Text;
using System.Windows.Forms;

namespace Guitar
{
    public partial class GuitarForm : Form
    {
        const int DEFAULT_MAX_HISTORY = 5;
        const string SETTING_MAX_HISTORY = "maxHistory";
        const string SETTING_GTEST_EXES = "gtest";
        const string SETTING_GTEST_PARAMS = "gtest-params";
        const string SETTING_GTEST_STARTUP_FOLDER = "gtest-startupFolder";
        const string SETTING_GTEST_FILTERS = "gtest-filters";

        List<string> Failures = new List<string>();
        private bool inWindows;
        private bool gotCommandlinePath = false;
        private bool isTestFail = false;
        private String commmandlinePath;
        private bool closeOnEsc;
        private Dictionary<string, ComboBox> controls;
        private int numPassed, numFailed, numSkipped, numDisabled;

        private readonly object runLock = new object();
        private readonly BackgroundWorker testWorker = new BackgroundWorker();
        private Process activeTestProcess;
        private bool stopRequested;
        private bool closeAfterRun;
        private long completedTests;
        private long expectedTests;

        private sealed class TestRun
        {
            public readonly ProcessStartInfo Listing;
            public readonly ProcessStartInfo Execution;
            public readonly int Repeat;

            public TestRun(ProcessStartInfo listing, ProcessStartInfo execution, int repeat)
            {
                Listing = listing;
                Execution = execution;
                Repeat = repeat;
            }
        }

        Configurator configurator;
        public GuitarForm()
        {
            initializeForm(); // TODO: find a way to call GuitarForm() from GuitarForm(String fileName)
            closeOnEsc = false;
        }
        public GuitarForm(String fileName)
        {
            initializeForm();

            guitarReceivedAPathToATestExecutable();
            setFileNameInputbox(fileName);
        }
        public GuitarForm(CommandLineParameters parameters)
        {
            initializeForm();

            if (parameters.testFilePath != "")
            {
                guitarReceivedAPathToATestExecutable();
            }
            setFileNameInputbox(parameters.testFilePath);

            if (parameters.autoCloseTimeout > 0)
            {
                formCloseTimer.Enabled = true;
                formCloseTimer.Interval = parameters.autoCloseTimeout * 1000;
                formCloseTimer.Tick += new System.EventHandler(formCloseTimer_Tick);
            }
            closeOnEsc = parameters.closeOnEsc;
        }
        private void initializeForm()
        {
            inWindows = (System.Environment.OSVersion.Platform != System.PlatformID.Unix && System.Environment.OSVersion.Platform != System.PlatformID.MacOSX);
            InitializeComponent();
            components.Add(testWorker);
            testWorker.DoWork += runTestsInBackground;
            testWorker.RunWorkerCompleted += testsCompleted;

            splitContainer2.Panel1Collapsed = true;

            controls = new Dictionary<string, ComboBox>();
            controls.Add(SETTING_GTEST_EXES, exeFilename);
            controls.Add(SETTING_GTEST_PARAMS, clParams);
            controls.Add(SETTING_GTEST_FILTERS, filter);
            controls.Add(SETTING_GTEST_STARTUP_FOLDER, startupFolder);

            configurator = new Configurator(controls);

            //setConfigurationFile();
        }

        private void guitarReceivedAPathToATestExecutable()
        {
            gotCommandlinePath = true;
        }
        private void setFileNameInputbox(String filename)
        {
            commmandlinePath = filename;
        }

        private void GuitarForm_Load(object sender, EventArgs e)
        {
            configurator.autoloadFromValues();

            if (gotCommandlinePath)
            {
                exeFilename.Text = commmandlinePath;
            }

            goBtn.Enabled = canRun();
            errorScreen3.Text = configurator.getFilePath();

            if (goBtn.Enabled)
            {
                goBtn_Click(sender, e);
            }
        }
        private void saveConfigurationToolStripMenuItem_Click(object sender, EventArgs e)
        {
            autoNewComboboxesItemsInHistory();
            configurator.saveSettings();
        }
        private void goBtn_Click(object sender, EventArgs e)
        {
            if (testWorker.IsBusy)
            {
                stopTests();
                return;
            }

            int repeat = Decimal.ToInt32(repeatCount.Value);
            if (repeat == 0)
            {
                MessageBox.Show("Use -1 to repeat until stopped, or enter a positive repeat count.");
                repeatCount.Focus();
                return;
            }

            try
            {
                autoNewComboboxesItemsInHistory();
                configurator.saveSettings();
                cls();
                calibrateProgressBar(0, repeat);

                TestRun run = new TestRun(createTestStartInfo(true), createTestStartInfo(false), repeat);
                stopRequested = false;
                isTestFail = false;
                optionsPanel.Enabled = false;
                goBtn.Text = "Stop";
                testWorker.RunWorkerAsync(run);
            }
            catch (Exception error)
            {
                optionsPanel.Enabled = true;
                goBtn.Text = "Go";
                goBtn.Enabled = canRun();
                MessageBox.Show(error.Message, "Could not start GoogleTest");
            }
        }

        private void runTestsInBackground(object sender, DoWorkEventArgs work)
        {
            TestRun run = (TestRun)work.Argument;
            work.Result = runTests(run.Listing, run.Execution, run.Repeat);
        }

        private int runTests(ProcessStartInfo listing, ProcessStartInfo execution, int repeat)
        {
            GoogleTestOutputParser parser = new GoogleTestOutputParser(this.advanceProgressBar, this.lineRead);
            using (Process listProcess = startTestProcess(listing))
            {
                if (listProcess == null)
                    return 0;

                int testCount = parser.countTests(listProcess.StandardOutput);
                listProcess.WaitForExit();
                Invoke((MethodInvoker)delegate { calibrateProgressBar(testCount, repeat); });
            }

            using (Process testProcess = startTestProcess(execution))
            {
                if (testProcess == null)
                    return 0;

                parser.parseTests(testProcess.StandardOutput);
                testProcess.WaitForExit();
                return testProcess.ExitCode;
            }
        }

        private Process startTestProcess(ProcessStartInfo startInfo)
        {
            lock (runLock)
            {
                if (stopRequested)
                    return null;

                activeTestProcess = Process.Start(startInfo);
                return activeTestProcess;
            }
        }

        private bool stopTests()
        {
            lock (runLock)
            {
                try
                {
                    if (activeTestProcess != null && !activeTestProcess.HasExited)
                        activeTestProcess.Kill();
                }
                catch (InvalidOperationException)
                {
                    // The process completed while Stop was being clicked.
                }
                catch (Win32Exception error)
                {
                    MessageBox.Show(error.Message, "Could not stop GoogleTest");
                    return false;
                }

                stopRequested = true;
            }

            goBtn.Enabled = false;
            lineLabel.Text = "Stopping...";
            return true;
        }

        private void testsCompleted(object sender, RunWorkerCompletedEventArgs e)
        {
            activeTestProcess = null;
            goBtn.Text = "Go";
            optionsPanel.Enabled = true;
            goBtn.Enabled = canRun();

            if (stopRequested)
            {
                lineLabel.Text = string.Format(
                    "Stopped after {0} test results: {1} passed, {2} failed, {3} skipped.",
                    completedTests, numPassed, numFailed, numSkipped);
            }
            else if (e.Error != null)
            {
                isTestFail = true;
                lineLabel.Text = "Could not complete the test run.";
                errorScreen3.Text = e.Error.Message;
            }
            else
            {
                showRunSummary((int)e.Result);
            }

            if (closeAfterRun)
                Close();
        }

        private void showRunSummary(int exitCode)
        {
            // Older gtest prints nothing per disabled test, so whatever the listing counted but was never
            // reported was disabled. A run that repeats until stopped has no expected total to compare with.
            bool continuous = repeatCount.Value == -1;
            long missing = continuous ? 0 : Math.Max(0, expectedTests - completedTests);
            long disabled = numDisabled + missing;      // newer gtest reports [ DISABLED ] via the callback
            long total = completedTests + missing;
            int ran = numPassed + numFailed;

            // Every test is accounted for now, including silent disabled ones
            progressBar.Value = (int)Math.Min(Int32.MaxValue, total);
            progressBar.SetCounts(numPassed, numFailed, numSkipped, (int)Math.Min(Int32.MaxValue, disabled));

            lineLabel.Text = string.Format(
                "Done {0} of {1}: {2} passed, {3} failed, {4} skipped, {5} disabled. Pass: {6}%",
                completedTests, total, numPassed, numFailed, numSkipped, disabled,
                ran > 0 ? (long)numPassed * 100 / ran : 100);

            if (numFailed == 0 && exitCode == 0)
            {
                isTestFail = false;
                if (numSkipped == 0)                    // otherwise keep the skip reason on screen
                    errorScreen3.Text = "All is well.";
            }
            else
            {
                isTestFail = true;
                if (numFailed == 0)                     // non-zero exit with no failed test = crash or abort
                    errorScreen3.Text = "Exit code " + exitCode + " but no test failed. Maybe an assertion or crash.";
            }
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            base.OnFormClosing(e);
            if (!e.Cancel && testWorker.IsBusy)
            {
                e.Cancel = true;
                closeAfterRun = stopTests();
            }
        }

        private void autoNewComboboxesItemsInHistory()
        {
            Dictionary<string, ComboBox>.Enumerator en = controls.GetEnumerator();
            while (en.MoveNext())
            {
                putNewItemOnHistorysTop(en.Current.Value);
            }
        }

        private void putNewItemOnHistorysTop(ComboBox cb)
        {
            // Is this an old item selection or a new item
            string selText = cb.Text;

            Boolean isNew = !cb.Items.Contains(selText);
            if (!isNew)
            {
                // remove older reference to same file
                cb.Items.Remove(selText);
            }
            cb.Items.Insert(0, selText);
            cb.SelectedIndex = 0;

            maintainHistoryLength(cb.Items);
        }
        private void maintainHistoryLength(ComboBox.ObjectCollection items)
        {
            if (items.Count > DEFAULT_MAX_HISTORY)
            {
                int lastIndex = items.Count - 1;
                items.RemoveAt(lastIndex);
            }

        }

        private void cls()
        {
            progressBar.Value = 0;
            progressBar.SetCounts(0, 0, 0, 0);
            failureListBox.Items.Clear();
            errorScreen3.Text = "";
            errorScreen3.Refresh();
        }

        private void calibrateProgressBar(int n, int repeat)
        {
            Failures.Clear();
            completedTests = 0;
            numPassed = numFailed = numSkipped = numDisabled = 0;
            expectedTests = (long)n * Math.Max(1, repeat);
            numTestsLabel.Text = repeat == -1 ? "Repeating" : expectedTests.ToString();
            numFailuresLabel.Text = "0";
            failureListBox.Items.Clear();

            progressBar.Value = 0;
            progressBar.Minimum = 0;
            progressBar.Maximum = (int)Math.Min(Int32.MaxValue, Math.Max(1, expectedTests));


            numTestsLabel.Refresh();
            numFailuresLabel.Refresh();
        }

        private ProcessStartInfo createTestStartInfo(bool onlyListTests)
        {
            ProcessStartInfo startInfo = new ProcessStartInfo(exeFilename.Text, buildArgs(onlyListTests));
            startInfo.UseShellExecute = false;
            startInfo.RedirectStandardOutput = true;
            startInfo.CreateNoWindow = onlyListTests || hideConsole.Checked;

            if (startupFolder.Text.Length != 0)
            {
                if (Directory.Exists(startupFolder.Text))
                    startInfo.WorkingDirectory = startupFolder.Text;
                else if (!onlyListTests)
                    MessageBox.Show("Selected startup folder not found.");
            }

            return startInfo;
        }

        private string buildArgs(bool onlyListTests)
        {
            StringBuilder cl = new StringBuilder(clParams.Text);
            if (onlyListTests)
            {
                cl.Append(" --gtest_list_tests");
            }
            else
            {
                int repeat = Decimal.ToInt32(repeatCount.Value);
                if (repeat != 1)
                    cl.Append(" --gtest_repeat=").Append(repeat.ToString(CultureInfo.InvariantCulture));
                if (failFast.Checked)
                    cl.Append(" --gtest_fail_fast");
            }

            if (shouldShuffle.Checked) cl.Append(" --gtest_shuffle");
            if (shouldRunDisabled.Checked) cl.Append(" --gtest_also_run_disabled_tests");
            if (filter.Text.Trim().Length > 0)
                cl.Append(" --gtest_filter=").Append(filter.Text.Trim());

            return cl.ToString();
        }

        private void lineRead(string line, bool countStage)
        {
            Invoke((MethodInvoker)delegate
            {
                if (!stopRequested)
                    lineLabel.Text = countStage ? "Counting tests... " + line : line;
            });
        }

        private static string SkipReason(string details)
        {
            if (string.IsNullOrEmpty(details)) return "";

            StringBuilder reason = new StringBuilder();
            foreach (string line in details.Split(new[] { "\r\n" }, StringSplitOptions.RemoveEmptyEntries))
            {
                if (line.TrimEnd().EndsWith(": Skipped"))     // GCC/Clang: t.cpp:4: Skipped   MSVC: t.cpp(4): Skipped
                    continue;
                if (reason.Length > 0) reason.Append("\r\n");
                reason.Append(line);
            }
            return reason.ToString();
        }

        private void advanceProgressBar(string testName, TestStatus status, string details)
        {
            // Called from the test worker thread; all UI work happens on the UI thread.
            Invoke((MethodInvoker)delegate
            {
                switch (status)
                {
                    case TestStatus.Passed:
                        numPassed++;
                        break;

                    case TestStatus.Failed:
                        numFailed++;
                        Failures.Add(details);                       // keep Failures[i] in step with Items[i]
                        failureListBox.Items.Add(testName);
                        break;

                    case TestStatus.Skipped:
                        numSkipped++;
                        string reason = SkipReason(details);
                        Failures.Add(reason.Length > 0 ? reason : "Skipped (no reason given)");
                        failureListBox.Items.Add("[skipped] " + testName);
                        break;

                    case TestStatus.Disabled:
                        numDisabled++;                               // counted and drawn grey, not listed
                        break;
                }

                if (status == TestStatus.Failed || status == TestStatus.Skipped)
                    failureListBox.SelectedIndex = 0;

                numFailuresLabel.Text = numFailed.ToString();        // was Failures.Count, which now includes skips

                // Segments are sized against Maximum. When more results arrive than the listing predicted
                // (always the case when repeating until stopped), grow Maximum so the bar shows each
                // result type's share of everything run so far instead of running off the end.
                completedTests++;
                int value = (int)Math.Min(Int32.MaxValue, completedTests);
                if (value > progressBar.Maximum)
                    progressBar.Maximum = value;
                progressBar.Value = value;

                // One colored segment per result type, sized by count
                progressBar.SetCounts(numPassed, numFailed, numSkipped, numDisabled);
            });
        }

        private void button1_Click(object sender, EventArgs e)
        {
            DialogResult r = openFileDialog1.ShowDialog();
            if (DialogResult.OK == r)
            {
                exeFilename.Text = openFileDialog1.FileName;
            }
        }

        private void exeFilename_TextChanged(object sender, EventArgs e)
        {
            if (!testWorker.IsBusy)
                goBtn.Enabled = canRun();
        }

        private bool canRun()
        {
            bool ret = System.IO.File.Exists(exeFilename.Text);

            if (inWindows)
            {
                ret = ret && (exeFilename.Text.TrimEnd().EndsWith("exe") || exeFilename.Text.TrimEnd().EndsWith("bat"));
            }
            return ret;
        }



        private void failureListBox_SelectedIndexChanged(object sender, EventArgs e)
        {
            int selected = failureListBox.SelectedIndex;
            if (selected >= 0 && selected < Failures.Count)
                errorScreen3.Text = Failures[selected];
        }

        private void buttonSelectStartupFolder_Click(object sender, EventArgs e)
        {
            try
            {
                string startupPath = Application.StartupPath;
                using (FolderBrowserDialog dialog = new FolderBrowserDialog())
                {
                    dialog.Description = "Select a startup folder";
                    dialog.ShowNewFolderButton = false;
                    dialog.RootFolder = Environment.SpecialFolder.MyComputer;

                    // Select current startup folder
                    if (startupFolder.Text != "")
                    {
                        if (System.IO.Directory.Exists(startupFolder.Text))
                            dialog.SelectedPath = startupFolder.Text;
                    }
                    else
                    {
                        // try to select folder where google test exe is located
                        string strExePath = exeFilename.Text;
                        if (System.IO.File.Exists(strExePath))
                        {
                            string folder = System.IO.Path.GetDirectoryName(strExePath);
                            dialog.SelectedPath = folder;
                        }
                    }

                    if (dialog.ShowDialog() == DialogResult.OK)
                    {
                        string folder = dialog.SelectedPath;
                        startupFolder.Text = folder;
                    }
                }
            }
            catch (Exception exc)
            {
                MessageBox.Show("Selection of a startup folder failed (" + exc.Message + ").");
            }
        }

        private void exitToolStripMenuItem_Click(object sender, EventArgs e)
        {
            Close();
        }

        private void aboutGuitarToolStripMenuItem_Click(object sender, EventArgs e)
        {
            MessageBox.Show("Guitar a UI for a Google Test (https://code.google.com/p/gtest-gbar/)", "About");
        }



        private void optionsToolStripMenuItem_Click(object sender, EventArgs e)
        {
            optionsToolStripMenuItem.Checked = splitContainer2.Panel1Collapsed;
            splitContainer2.Panel1Collapsed = !splitContainer2.Panel1Collapsed;

        }

        private void formCloseTimer_Tick(object sender, EventArgs e)
        {
            if (!testWorker.IsBusy && !isTestFail)
            {
                Close();
            }
        }

        private void GuitarForm_KeyPress(object sender, KeyPressEventArgs e)
        {
            if (e.KeyChar == 27 && closeOnEsc)
            {
                Close();
            }
        }
    }
}
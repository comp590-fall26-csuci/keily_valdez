using System.Collections.Generic;
using System.IO;
using System.Text;
using NUnit.Framework;

namespace Guitar.Tests
{
    /// <summary>
    /// The parser now reports a TestStatus (passed, failed, skipped) with each result.
    /// </summary>
    [TestFixture]
    public class GoogleTestOutputParserTests
    {
        private sealed class Result
        {
            public readonly string Name;
            public readonly TestStatus Status;
            public readonly string Details;

            public Result(string name, TestStatus status, string details)
            {
                Name = name;
                Status = status;
                Details = details;
            }

            public override string ToString()
            {
                return Name + " " + Status;
            }
        }

        private static List<Result> Run(params string[] output)
        {
            List<Result> results = new List<Result>();
            GoogleTestOutputParser parser = new GoogleTestOutputParser(
                delegate (string name, TestStatus status, string details) { results.Add(new Result(name, status, details)); },
                delegate (string line, bool countOnly) { });

            string text = string.Join("\n", output) + "\n";
            parser.parseTests(new StreamReader(new MemoryStream(Encoding.UTF8.GetBytes(text))));
            return results;
        }

        private static string[] Describe(List<Result> results)
        {
            return results.ConvertAll(r => r.ToString()).ToArray();
        }

        [Test]
        public void MixedRun_ReportsEachTestWithItsStatusAndDetails()
        {
            List<Result> results = Run(
                "[==========] Running 3 tests from 1 test suite.",
                "[ RUN      ] Suite.Pass",
                "[       OK ] Suite.Pass (0 ms)",
                "[ RUN      ] Suite.Skip",
                "t.cpp:4: Skipped",
                "not ready yet",
                "[  SKIPPED ] Suite.Skip (0 ms)",
                "[ RUN      ] Suite.Fail",
                "t.cpp(10): error: Value of: x",
                "[  FAILED  ] Suite.Fail (0 ms)");

            Assert.AreEqual(new[] { "Suite.Pass Passed", "Suite.Skip Skipped", "Suite.Fail Failed" }, Describe(results));
            Assert.IsNull(results[0].Details);
            Assert.AreEqual("t.cpp:4: Skipped\r\nnot ready yet\r\n", results[1].Details);
            Assert.AreEqual("t.cpp(10): error:\r\nValue of: x\r\n", results[2].Details, "error text starts on its own line");
        }

        // gtest ends a run by listing the failed tests again; the last test that ran
        // must not be reported a second time from that list.
        [Test]
        public void EndOfRunList_DoesNotReportTheLastTestTwice()
        {
            List<Result> results = Run(
                "[ RUN      ] Suite.Pass",
                "[       OK ] Suite.Pass (0 ms)",
                "[ RUN      ] Suite.Fail",
                "t.cpp:10: Failure",
                "[  FAILED  ] Suite.Fail (0 ms)",
                "[==========] 2 tests from 1 test suite ran. (0 ms total)",
                "[  PASSED  ] 1 test.",
                "[  FAILED  ] 1 test, listed below:",
                "[  FAILED  ] Suite.Fail",
                "",
                " 1 FAILED TEST");

            Assert.AreEqual(new[] { "Suite.Pass Passed", "Suite.Fail Failed" }, Describe(results));
        }
    }
}

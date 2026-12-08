using System;
using System.Collections.Generic;
using System.Text;
using System.IO;
using System.Text.RegularExpressions;

namespace Guitar
{
    enum TestStatus { Passed, Failed, Skipped, Disabled };
    delegate void TestComplete(string testName, TestStatus status, string error);
    delegate void LineRead(string line, bool countOnly);



    class GoogleTestOutputParser
    {

        private string currentTestName;
        private static Regex TEST_START = new Regex(@"\[ RUN      ] ([\w/]+\.[\w/]+)");
        private static Regex TEST_DISABLED = new Regex(@"^\[ DISABLED \] ([\w/]+\.[\w/]+)");

        private TestComplete notifyTestComplete;
        private LineRead notifyLineRead;

        private string potentialErrorText;
        private int numTests = 0;
        private int checkNumTests = 0;
        private bool modeCountOnly;

        public GoogleTestOutputParser(TestComplete a, LineRead b)
        {
            notifyTestComplete = a;
            notifyLineRead = b;
        }

        private void parseLine(String parsedLine)
        {
            if (modeCountOnly)
            {
                if (parsedLine.StartsWith("  ") && parsedLine.Length != 2) numTests++;
                return;
            }

            Match m = TEST_START.Match(parsedLine);
            if(m.Success)
            {
                currentTestName = m.Groups[1].Value;
                potentialErrorText = "";
                return;
            }
            if(currentTestName == null)
            {
                return;
            }


            if (parsedLine.StartsWith("[       OK ] " + currentTestName))
            {
                Finish(TestStatus.Passed, null);
            }
            else if (parsedLine.StartsWith("[  FAILED  ] " + currentTestName))
            {
                Finish(TestStatus.Failed, potentialErrorText);
            }
            else if (parsedLine.StartsWith("[  SKIPPED ] " + currentTestName))
            {
                Finish(TestStatus.Skipped, potentialErrorText);
            }
            else if (!parsedLine.StartsWith("["))
            {
                int idx = parsedLine.IndexOf(": error:");
                if (idx != -1)
                {
                    int at = idx + 8;
                    parsedLine = parsedLine.Remove(at, 1).Insert(at, "\r\n");
                }
                potentialErrorText += parsedLine + "\r\n";
            }

        }

        //int i = 0;
        private void parseInputStream(StreamReader input)
        {
            //i++; StreamWriter debugStream = new StreamWriter(@"C:\Users\Julian\Desktop\log" + i + ".txt");

            String line; 
            while ((line = input.ReadLine()) != null)
            {
                //debugStream.WriteLine(line);
                
                notifyLineRead(line, modeCountOnly);
                parseLine(line);
            }
            
            //debugStream.Close();
        }

        public int countTests(StreamReader input)
        {
            numTests = 0;
            modeCountOnly = true;
            parseInputStream(input);
            return numTests;
        }

        public void parseTests(StreamReader input)
        {
            modeCountOnly = false;
            parseInputStream(input);
        }

        private void Finish(TestStatus status, string details)
        {
            notifyTestComplete(currentTestName, status, details);
        }
    }

}

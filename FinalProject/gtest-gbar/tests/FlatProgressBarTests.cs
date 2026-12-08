using System.Drawing;
using NUnit.Framework;

namespace Guitar.Tests
{
    /// <summary>
    /// FlatProgressBar draws one segment per result type.
    /// </summary>
    [TestFixture]
    public class FlatProgressBarTests
    {
        [Test]
        public void Counts_DrawOneSegmentPerStatus_InOrder_SizedByCount()
        {
            using (FlatProgressBar bar = new FlatProgressBar())
            {
                bar.Size = new Size(102, 12);       // 100 px inside the 1 px border
                bar.BackColor = Color.White;
                bar.Maximum = 100;

                bar.SetCounts(50, 20, 20, 10);      // passed, failed, skipped, disabled

                Assert.AreEqual("green:50 red:20 gold:20 gray:10", BarPixels.Runs(bar));
            }
        }
    }
}

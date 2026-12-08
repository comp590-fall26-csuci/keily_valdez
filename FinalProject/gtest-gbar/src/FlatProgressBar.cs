using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace Guitar
{
    /// <summary>
    /// Self-drawn progress bar, no Windows theme, no animation.
    /// Two modes:
    ///   - Segments: after SetCounts(...), draws passed/failed/skipped/disabled side by side,
    ///     each sized by its share of Maximum.
    ///   - Single fill: with no counts set, fills Value/Maximum in ProgressBarColor.
    /// </summary>
    public class FlatProgressBar : Control
    {
        private const int MinSegmentWidth = 3;   // keeps a single failure visible on a long bar

        private int minimum = 0;
        private int maximum = 100;
        private int current = 0;
        private Color barColor = Color.Green;

        private int passed, failed, skipped, disabled;
        private Color passedColor = Color.Green;
        private Color failedColor = Color.Red;
        private Color skippedColor = Color.Gold;
        private Color disabledColor = Color.Gray;

        public FlatProgressBar()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer |
                     ControlStyles.ResizeRedraw, true);
            SetStyle(ControlStyles.Selectable, false);
            BackColor = SystemColors.Control;
        }

        // ---- range / value -------------------------------------------------

        [DefaultValue(0)]
        public int Minimum
        {
            get { return minimum; }
            set
            {
                minimum = value;
                if (maximum < minimum) maximum = minimum;
                current = Clamp(current);
                Invalidate();
            }
        }

        [DefaultValue(100)]
        public int Maximum
        {
            get { return maximum; }
            set
            {
                maximum = value;
                if (minimum > maximum) minimum = maximum;
                current = Clamp(current);
                Invalidate();
            }
        }

        /// <summary>Clamped to [Minimum, Maximum] instead of throwing like ProgressBar does.</summary>
        [DefaultValue(0)]
        public int Value
        {
            get { return current; }
            set
            {
                int v = Clamp(value);
                if (v == current) return;
                current = v;
                Invalidate();
            }
        }

        /// <summary>Fill color used when no segment counts are set.</summary>
        public Color ProgressBarColor
        {
            get { return barColor; }
            set { if (barColor != value) { barColor = value; Invalidate(); } }
        }

        // ---- segments ------------------------------------------------------

        /// <summary>Draw one segment per result. Pass all zeros to go back to single-fill mode.</summary>
        public void SetCounts(int passed, int failed, int skipped, int disabled)
        {
            this.passed = Math.Max(0, passed);
            this.failed = Math.Max(0, failed);
            this.skipped = Math.Max(0, skipped);
            this.disabled = Math.Max(0, disabled);
            Invalidate();
        }

        public Color PassedColor { get { return passedColor; } set { passedColor = value; Invalidate(); } }
        public Color FailedColor { get { return failedColor; } set { failedColor = value; Invalidate(); } }
        public Color SkippedColor { get { return skippedColor; } set { skippedColor = value; Invalidate(); } }
        public Color DisabledColor { get { return disabledColor; } set { disabledColor = value; Invalidate(); } }

        private bool HasCounts
        {
            get { return passed + failed + skipped + disabled > 0; }
        }

        // ---- painting ------------------------------------------------------

        private int Clamp(int v)
        {
            return Math.Max(minimum, Math.Min(maximum, v));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            Rectangle r = ClientRectangle;

            using (SolidBrush bg = new SolidBrush(BackColor))
                g.FillRectangle(bg, r);

            if (r.Width > 2 && r.Height > 2)
            {
                Rectangle inner = new Rectangle(r.X + 1, r.Y + 1, r.Width - 2, r.Height - 2);
                if (HasCounts) DrawSegments(g, inner);
                else DrawSingleFill(g, inner);
            }

            ControlPaint.DrawBorder(g, r, SystemColors.ControlDark, ButtonBorderStyle.Solid);
        }

        private void DrawSingleFill(Graphics g, Rectangle inner)
        {
            int range = maximum - minimum;
            if (range <= 0 || current <= minimum) return;

            int w = (int)((long)inner.Width * (current - minimum) / range);
            FillSegment(g, new Rectangle(inner.X, inner.Y, w, inner.Height), barColor);
        }

        private void DrawSegments(Graphics g, Rectangle inner)
        {
            int range = maximum - minimum;
            if (range <= 0) return;

            int[] counts = { passed, failed, skipped, disabled };
            Color[] colors = { passedColor, failedColor, skippedColor, disabledColor };
            int[] widths = new int[counts.Length];

            // Widths from cumulative positions, so rounding never leaves gaps between segments
            long cumulative = 0;
            int prevX = 0;
            for (int i = 0; i < counts.Length; i++)
            {
                cumulative += counts[i];
                int x = (int)Math.Min(inner.Width, (long)inner.Width * cumulative / range);
                widths[i] = x - prevX;
                prevX = x;
            }

            // Make tiny non-empty segments visible; take the pixels from the widest one
            int widest = 0;
            for (int i = 1; i < widths.Length; i++)
                if (widths[i] > widths[widest]) widest = i;

            for (int i = 0; i < widths.Length; i++)
            {
                if (i == widest || counts[i] == 0 || widths[i] >= MinSegmentWidth) continue;
                int need = Math.Min(MinSegmentWidth - widths[i], widths[widest]);
                widths[widest] -= need;
                widths[i] += need;
            }

            int xPos = inner.X;
            for (int i = 0; i < widths.Length; i++)
            {
                if (widths[i] <= 0) continue;
                FillSegment(g, new Rectangle(xPos, inner.Y, widths[i], inner.Height), colors[i]);
                xPos += widths[i];
            }
        }

        private static void FillSegment(Graphics g, Rectangle rect, Color color)
        {
            if (rect.Width <= 0 || rect.Height <= 0) return;
            using (LinearGradientBrush brush = new LinearGradientBrush(
                       rect, ControlPaint.Light(color), color, LinearGradientMode.Vertical))
            {
                g.FillRectangle(brush, rect);
            }
        }
    }
}
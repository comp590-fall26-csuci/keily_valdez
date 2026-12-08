using System;
using System.Drawing;
using System.Reflection;
using System.Runtime.ExceptionServices;
using System.Text;
using System.Windows.Forms;

namespace Guitar.Tests
{
    /// <summary>
    /// Reflection access to private members, so the app needs no changes to be tested.
    /// </summary>
    static class Priv
    {
        private const BindingFlags Any =
            BindingFlags.Instance | BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic;

        public static object Call(object target, string name, params object[] args)
        {
            Type type = target.GetType();
            MethodInfo method = type.GetMethod(name, Any);
            if (method == null)
                throw new MissingMethodException(type.FullName, name);
            try
            {
                return method.Invoke(target, args);
            }
            catch (TargetInvocationException e)
            {
                // Surface the app's own exception, not the reflection wrapper
                ExceptionDispatchInfo.Capture(e.InnerException).Throw();
                throw;
            }
        }

        public static T Get<T>(object target, string name)
        {
            FieldInfo field = target.GetType().GetField(name, Any);
            if (field == null)
                throw new MissingFieldException(target.GetType().FullName, name);
            return (T)field.GetValue(target);
        }
    }

    /// <summary>
    /// Paints a FlatProgressBar into a bitmap and describes what was drawn.
    /// </summary>
    static class BarPixels
    {
        /// <summary>
        /// The middle pixel row inside the 1 px border, as runs of colour names,
        /// e.g. "green:50 red:20 bg:30". "bg" is the bar's own BackColor.
        /// </summary>
        public static string Runs(FlatProgressBar bar)
        {
            using (Bitmap bmp = new Bitmap(bar.Width, bar.Height))
            {
                using (Graphics g = Graphics.FromImage(bmp))
                    Priv.Call(bar, "OnPaint", new PaintEventArgs(g, new Rectangle(0, 0, bar.Width, bar.Height)));

                int y = bar.Height / 2;
                StringBuilder runs = new StringBuilder();
                string current = null;
                int length = 0;
                for (int x = 1; x < bar.Width - 1; x++)
                {
                    string name = ColorName(bmp.GetPixel(x, y), bar.BackColor);
                    if (name == current)
                    {
                        length++;
                        continue;
                    }
                    if (current != null)
                        runs.Append(current).Append(':').Append(length).Append(' ');
                    current = name;
                    length = 1;
                }
                if (current != null)
                    runs.Append(current).Append(':').Append(length);
                return runs.ToString().Trim();
            }
        }

        // Segments are vertical gradients, so name them by hue rather than by exact value
        private static string ColorName(Color c, Color background)
        {
            if (c.ToArgb() == background.ToArgb()) return "bg";
            if (c.GetSaturation() < 0.15f) return "gray";

            float hue = c.GetHue();
            if (hue < 20 || hue >= 340) return "red";
            if (hue >= 35 && hue < 70) return "gold";
            if (hue >= 90 && hue < 150) return "green";
            return "?" + c.R + "," + c.G + "," + c.B;
        }
    }
}

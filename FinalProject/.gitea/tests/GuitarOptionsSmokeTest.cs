using System;
using System.IO;
using System.Reflection;
using System.Windows.Forms;

internal static class GuitarOptionsSmokeTest
{
    private const BindingFlags PrivateInstance = BindingFlags.Instance | BindingFlags.NonPublic;

    [STAThread]
    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: GuitarOptionsSmokeTest.exe <path-to-Guitar.exe>");
            return 1;
        }

        try
        {
            Assembly assembly = Assembly.LoadFrom(Path.GetFullPath(args[0]));
            Type formType = assembly.GetType("Guitar.GuitarForm", true);
            using (Form form = (Form)Activator.CreateInstance(formType))
            {
                CheckOptions(form);
            }

            Console.WriteLine("Guitar repeat and fail-fast argument checks passed.");
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error);
            return 1;
        }
    }

    private static void CheckOptions(Form form)
    {
        NumericUpDown repeat = FindField<NumericUpDown>(form, "repeatCount");
        CheckBox failFast = FindField<CheckBox>(form, "failFast");
        ComboBox parameters = FindField<ComboBox>(form, "clParams");
        MethodInfo buildArgs = form.GetType().GetMethod("buildArgs", PrivateInstance);
        Require(buildArgs != null, "Guitar's argument builder is missing.");
        Require(repeat.Minimum == -1 && repeat.Value == 1, "Repeat must accept -1 and default to 1.");
        Require(!failFast.Checked, "Fail fast must default to off.");

        parameters.Text = "--gtest_color=no";
        string defaults = BuildArgs(form, buildArgs, false);
        Require(HasFlag(defaults, "--gtest_color=no"), "Custom command-line arguments were lost.");
        Require(!defaults.Contains("--gtest_repeat="), "The default should run once.");
        Require(!HasFlag(defaults, "--gtest_fail_fast"), "Fail fast was enabled by default.");

        repeat.Value = 3;
        failFast.Checked = true;
        string execution = BuildArgs(form, buildArgs, false);
        Require(HasFlag(execution, "--gtest_repeat=3"), "Repeat did not pass the chosen count.");
        Require(HasFlag(execution, "--gtest_fail_fast"), "Checkbox did not enable fail fast.");
        Require(!HasFlag(execution, "--gtest_list_tests"), "The real test run was switched to discovery.");

        string discovery = BuildArgs(form, buildArgs, true);
        Require(HasFlag(discovery, "--gtest_list_tests"), "The discovery run must list tests.");
        Require(!discovery.Contains("--gtest_repeat="), "Discovery must not repeat tests.");
        Require(!HasFlag(discovery, "--gtest_fail_fast"), "Discovery must not enable fail fast.");

        repeat.Value = -1;
        failFast.Checked = false;
        string continuous = BuildArgs(form, buildArgs, false);
        Require(HasFlag(continuous, "--gtest_repeat=-1"), "Continuous mode did not pass -1.");
        Require(!HasFlag(continuous, "--gtest_fail_fast"), "Unchecking fail fast did not turn it off.");
    }

    private static T FindField<T>(Form form, string name) where T : class
    {
        FieldInfo field = form.GetType().GetField(name, PrivateInstance);
        T value = field == null ? null : field.GetValue(form) as T;
        Require(value != null, "Missing Guitar control: " + name);
        return value;
    }

    private static string BuildArgs(Form form, MethodInfo buildArgs, bool discovery)
    {
        return (string)buildArgs.Invoke(form, new object[] { discovery });
    }

    private static bool HasFlag(string arguments, string flag)
    {
        return Array.IndexOf(arguments.Split(new char[] { ' ', '\t' },
                                             StringSplitOptions.RemoveEmptyEntries), flag) >= 0;
    }

    private static void Require(bool passed, string message)
    {
        if (!passed)
            throw new InvalidOperationException(message);
    }
}

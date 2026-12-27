// Standalone companion for the developer's local Windows copy. No network or global hotkeys.
using System;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.Diagnostics;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using System.Threading;
using Timer = System.Windows.Forms.Timer;

namespace MiniPower
{
    public sealed class Field
    {
        public string Key, Label, Unit;
        public float Min, Max, Step, Default;
    }
    sealed class Preview : ApplicationContext
    {
        [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr handle, out int id);
        [DllImport("user32.dll")] static extern short GetAsyncKeyState(int key);
        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr handle);
        [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
        readonly MemoryMappedFile file;
        readonly MemoryMappedViewAccessor view;
        readonly Timer poll = new Timer { Interval=22 };
        readonly DirectorPanel panel;
        readonly Process game;
        readonly bool verify;
        readonly string dir;
        readonly Stopwatch clock=Stopwatch.StartNew();
        int seq, pulse, phase;
        bool f12, esc, open, freeze, modal;
        float[] values;
        readonly int me=Process.GetCurrentProcess().Id;
        static readonly string root=AppDomain.CurrentDomain.BaseDirectory;
        static readonly string report=Path.Combine(root,"Director-test.txt");
        static float[] DefaultSet() {return Array.ConvertAll(Fields.All,f=>f.Default);}
        void Apply(float[] next)
        {
            values=(float[])next.Clone();
            Send();
        }
        void Send()
        {
            view.Write(0,++seq);
            Thread.MemoryBarrier();
            view.Write(4,values.Length);
            view.Write(8,open?1:0);
            view.Write(12,freeze?1:0);
            view.WriteArray(32,values,0,values.Length);
            Thread.MemoryBarrier();
            view.Write(0,++seq);
        }
        void HideTool()
        {
            panel.Hide(); open=freeze=false; Send();
            if(!game.HasExited) {game.Refresh();SetForegroundWindow(game.MainWindowHandle);}
        }
        void Toggle()
        {
            if(open){HideTool();return;}
            open=true; freeze=panel.Freeze; Send();
            if(!verify){
                game.Refresh();
                var area=Screen.FromHandle(game.MainWindowHandle).WorkingArea;
                if(panel.Tag==null){
                    panel.StartPosition=FormStartPosition.Manual;
                    panel.Height=Math.Min(panel.Height,area.Height-24);
                    panel.Location=new Point(area.Right-panel.Width-18,area.Y+12);
                    panel.Tag="positioned";
                }
                panel.Show();panel.Activate();
            }
        }
        void Tick(object sender, EventArgs e)
        {
            if(game.HasExited){
                if(verify){
                    File.AppendAllText(report,"Exit "+game.ExitCode+" phase "+phase+Environment.NewLine);
                    if(game.ExitCode!=0 || phase<7 || view.ReadInt32(28)!=9) Environment.ExitCode=1;
                }
                poll.Stop();ExitThread();return;
            }
            view.Write(16,++pulse);
            if(verify){VerifyFrames();return;}
            int front;GetWindowThreadProcessId(GetForegroundWindow(),out front);
            bool key=(GetAsyncKeyState(0x7B)&0x8000)!=0, escape=(GetAsyncKeyState(0x1B)&0x8000)!=0;
            modal=open && !panel.Enabled;
            if(!modal && (front==game.Id||front==me)){
                if(key&&!f12) Toggle();
                else if(escape&&!esc&&open&&front==me) HideTool();
            }
            f12=key;esc=escape;
            if(open && panel.Freeze!=freeze){freeze=panel.Freeze;Send();}
        }
        void VerifyFrames()
        {
            if(clock.Elapsed.TotalSeconds>150){
                File.AppendAllText(report,"No response from test game at phase "+phase+Environment.NewLine);
                Environment.ExitCode=2;game.CloseMainWindow();ExitThread();return;
            }
            if(view.ReadInt32(20)!=seq || clock.Elapsed.TotalSeconds<1.6) return;
            if(phase==0) Toggle();
            if(phase==1 || phase==3 || phase==5) view.Write(24,(phase+1)/2);
            if(phase==2 || phase==4 || phase==6){
                if(view.ReadInt32(28)!=phase/2)return;
                if(phase==2) Apply(Array.ConvertAll(Fields.All, f=>
                    f.Key.ToLowerInvariant().Contains("exposure") ? f.Max :
                    f.Key=="SatGain" ? f.Min : f.Default));
                if(phase==4) Apply(DefaultSet());
                if(phase==6) view.Write(24,9);
            }
            if(phase==7 && view.ReadInt32(28)!=9) return;
            if(phase<8){
                File.AppendAllText(report,"Game ack "+seq+", phase "+phase+" complete"+Environment.NewLine);
                phase++;clock.Restart();
            }
        }
        Preview(bool qa)
        {
            verify=qa;
            string name=Guid.NewGuid().ToString("B").ToUpperInvariant();
            file=MemoryMappedFile.CreateNew(name,4096);view=file.CreateViewAccessor();
            values=DefaultSet();
            panel=new DirectorPanel(Fields.All,Fields.Version,Apply,HideTool);
            if(verify) File.WriteAllText(report,panel.SelfTest()+Environment.NewLine);
            Send();
            dir=Path.Combine(root,"Windows");
            var bin=Path.Combine(dir,@"Solarwerk\Binaries\Win64\Solarwerk.exe");
            var area=Screen.PrimaryScreen.WorkingArea;
            int w=Math.Min(1920,Math.Max(960,area.Width-110)),h=Math.Min(1080,Math.Max(540,area.Height-100));
            var start=new ProcessStartInfo(bin){
                WorkingDirectory=dir,UseShellExecute=false,
                Arguments=qa?"-SolarDirectorQA -RenderOffscreen -unattended -NoSplash -windowed -ResX=1280 -ResY=720 -nosound -norhithread -graphicsadapter=0":
                    "-windowed -NoSplash -ResX="+w+" -ResY="+h
            };
            start.EnvironmentVariables["MP_DIRECTOR_SESSION"]=name;
            game=Process.Start(start);
            poll.Tick+=Tick;poll.Start();
        }
        protected override void Dispose(bool disposing)
        {
            if(disposing){poll.Dispose();panel.Dispose();game.Dispose();view.Dispose();file.Dispose();}
            base.Dispose(disposing);
        }
        [STAThread] static int Main(string[] args)
        {
            bool qa=Array.IndexOf(args,"--verify")>=0;
            try {
                SetProcessDPIAware();
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
                using(var app=new Preview(qa))Application.Run(app);
                return Environment.ExitCode;
            } catch(Exception e){
                if(qa) File.AppendAllText(report,e+Environment.NewLine);
                else MessageBox.Show(e.Message,"Mini Power",MessageBoxButtons.OK,MessageBoxIcon.Error);
                return 1;
            }
        }
    }
}
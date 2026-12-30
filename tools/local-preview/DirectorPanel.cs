// Private, local-only preview control. No game save or user preferences are touched at startup.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace MiniPower
{
    public sealed class DirectorPanel : Form
    {
        static readonly CultureInfo Inv = CultureInfo.InvariantCulture;
        static readonly Color Ink = Hex(0x0B1524), Deck = Hex(0x101F31), Rim = Hex(0x2A415B),
            Dim = Hex(0xA6BAD0), Paper = Hex(0xF1F7FF), Sky = Hex(0x75D5FF), Blue = Hex(0x209BD1);
        static Color Hex(int rgb) { return Color.FromArgb(unchecked((int)0xFF000000) | rgb); }
        readonly Axis[] axes;
        readonly string identity, folder;
        readonly Action hidePanel;
        Action<float[]> apply;
        readonly int[] defaults;
        int[] a, b;
        bool comparing, painting;
        readonly float zoom;
        readonly Font small, strong, titleFont, digits;
        readonly Strip list;
        readonly Label status, count;
        readonly CheckBox freeze;
        readonly KeyButton showA, showB, snapshot;
        readonly ToolTip tips = new ToolTip();
        readonly Tuner[] rows;
        readonly Panel header;
        Point? dragOffset;
        public bool Freeze { get { return freeze.Checked; } }

        // Keep the normal slider grid. Two historic defaults fell between
        // ticks. Retain them exactly across import, A/B, export and reload.
        sealed class Axis
        {
            const int HistoricTick=-1;
            readonly decimal? historic;
            public readonly string Name, Caption, Unit;
            public readonly decimal Low, High, Step;
            public readonly int End, Initial, Places;
            public Axis(Field f)
            {
                if (f == null || !Regex.IsMatch(f.Key ?? "", @"\A[A-Za-z_][A-Za-z0-9_.-]{0,63}\z") ||
                    f.Key == "__proto__" || f.Key == "constructor" || f.Key == "prototype")
                    throw new ArgumentException("参数名无效");
                Name = f.Key;
                if (Name=="SunGain") historic=.72m;
                if (Name=="SunWidth") historic=1.60m;
                Caption = String.IsNullOrWhiteSpace(f.Label) ? Name : f.Label;
                Unit = f.Unit ?? "";
                Low = (decimal)f.Min; High = (decimal)f.Max; Step = (decimal)f.Step;
                if (Step <= 0 || High <= Low || (High-Low) % Step != 0 || (High-Low) / Step > 10000000)
                    throw new ArgumentException(Caption + " 的上下限与步长不匹配");
                End = (int)((High-Low) / Step);
                Initial = Tick((decimal)f.Default);
                Places = Math.Max(Precision(Step),Precision(Low));
            }
            static int Precision(decimal value)
            {
                string text=value.ToString("0.############################",Inv);
                return text.IndexOf('.')<0 ? 0 : text.Length-text.IndexOf('.')-1;
            }
            public int Tick(decimal value)
            {
                if (value==historic && value>=Low && value<=High && (value-Low)%Step!=0)
                    return HistoricTick;
                if (value < Low || value > High || (value-Low) % Step != 0)
                    throw new InvalidDataException(Caption + " 超出范围或不符合步长");
                return (int)((value-Low) / Step);
            }
            public decimal Value(int tick) { return tick==HistoricTick ? historic.Value : Low + Step * tick; }
            public decimal Position(int tick) { return tick==HistoricTick ? (historic.Value-Low)/Step : tick; }
            public string Format(int tick) { return Value(tick).ToString("F" + Places, Inv); }
            public string Measure(int tick) { return Unit=="f/" ? Unit+Format(tick) : Format(tick)+" "+Unit; }
        }

        int D(int x) { return (int)Math.Round(x * zoom); }
        void Place(Control parent, Control c, int x, int y, int w, int h)
        {
            c.SetBounds(D(x),D(y),D(x+w)-D(x),D(y+h)-D(y));
            parent.Controls.Add(c);
        }
        Label Caption(Control parent, string text, Font font, Color ink, int x, int y, int w, int h)
        {
            var c = new Label { Text=text, ForeColor=ink, Font=font, AutoSize=false, UseMnemonic=false,
                AutoEllipsis=true, TextAlign=ContentAlignment.MiddleLeft, BackColor=Color.Transparent };
            Place(parent,c,x,y,w,h);
            return c;
        }
        KeyButton ButtonAt(Control parent, string name, int x, int y, int w, int h, Action fn)
        {
            var c = new KeyButton { Text=name, AccessibleName=name, Cursor=Cursors.Hand, Font=Font };
            c.Click += delegate { Guard(fn); };
            Place(parent,c,x,y,w,h);
            return c;
        }
        void DragHandle(Control c)
        {
            c.MouseDown += delegate(object sender, MouseEventArgs e) {
                if (e.Button != MouseButtons.Left) return;
                Point p = Control.MousePosition;
                dragOffset = new Point(p.X-Left,p.Y-Top);
                c.Capture = true;
            };
            c.MouseMove += delegate {
                if (!dragOffset.HasValue || !c.Capture) return;
                Point p = Control.MousePosition;
                Rectangle work = Screen.FromPoint(p).WorkingArea;
                Location = new Point(Math.Max(work.Left,Math.Min(work.Right-Width,p.X-dragOffset.Value.X)),
                    Math.Max(work.Top,Math.Min(work.Bottom-Height,p.Y-dragOffset.Value.Y)));
            };
            c.MouseCaptureChanged += delegate { dragOffset = null; };
            c.MouseUp += delegate { c.Capture=false; dragOffset=null; };
        }

        public DirectorPanel(Field[] fields, string version, Action<float[]> apply, Action hidePanel)
        {
            if (fields==null || fields.Length==0 || fields.Length>256 || apply==null || hidePanel==null)
                throw new ArgumentException("缺少面板参数或预览回调");
            if (!Regex.IsMatch(version ?? "",@"\A[A-Za-z0-9][A-Za-z0-9_.-]{0,62}[A-Za-z0-9_-]?\z") ||
                version.EndsWith(".",StringComparison.Ordinal) ||
                Regex.IsMatch(version,@"^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\.|$)",RegexOptions.IgnoreCase))
                throw new ArgumentException("版本号无效");
            identity = "MiniPower.Director." + version;
            folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "MiniPower","Director",version);
            this.apply=apply;
            this.hidePanel=hidePanel;
            axes=Array.ConvertAll(fields,f=>new Axis(f));
            if (axes.Select(x=>x.Name).Distinct(StringComparer.Ordinal).Count()!=axes.Length)
                throw new ArgumentException("参数名重复");
            defaults=Array.ConvertAll(axes,x=>x.Initial);
            a=(int[])defaults.Clone(); b=(int[])defaults.Clone();

            AutoScaleMode=AutoScaleMode.None;
            FormBorderStyle=FormBorderStyle.None;
            StartPosition=FormStartPosition.Manual;
            TopMost=true; ShowInTaskbar=false; ShowIcon=false;
            BackColor=Ink; ForeColor=Paper; DoubleBuffered=true;
            Text="Mini Power · 实时调校";
            Rectangle screen=Screen.FromPoint(Control.MousePosition).WorkingArea;
            using (var g=Graphics.FromHwnd(IntPtr.Zero))
                zoom=Math.Max(0.75f,Math.Min(g.DpiX/96f,Math.Min((screen.Width-12)/416f,(screen.Height-12)/362f)));
            Font=new Font("Microsoft YaHei UI",13*zoom,FontStyle.Regular,GraphicsUnit.Pixel);
            small=new Font(Font.FontFamily,12*zoom,FontStyle.Regular,GraphicsUnit.Pixel);
            strong=new Font(Font.FontFamily,13*zoom,FontStyle.Bold,GraphicsUnit.Pixel);
            titleFont=new Font(Font.FontFamily,17*zoom,FontStyle.Bold,GraphicsUnit.Pixel);
            digits=new Font("Consolas",15*zoom,FontStyle.Bold,GraphicsUnit.Pixel);
            int h=Math.Min((int)((screen.Height-24)/zoom),Math.Min(671,207+Math.Max(3,axes.Length)*58));
            ClientSize=new Size(D(416),D(h));
            Location=new Point(screen.Right-Width-D(12),screen.Top+Math.Max(0,(screen.Height-Height)/2));
            SuspendLayout();

            header=new Panel { BackColor=Ink };
            Place(this,header,1,1,414,49);
            header.Paint += delegate(object sender,PaintEventArgs e) {
                var gfx=e.Graphics;
                gfx.SmoothingMode=SmoothingMode.AntiAlias;
                using (Pen p=new Pen(Sky,Math.Max(1f,zoom*1.6f)))
                using (Brush dot=new SolidBrush(Sky))
                    for (int i=0;i<3;i++) {
                        int cy=D(16+8*i), cx=D(i==1?31:21);
                        gfx.DrawLine(p,D(16),cy,D(36),cy);
                        gfx.FillEllipse(dot,cx-D(3),cy-D(3),D(6),D(6));
                    }
            };
            DragHandle(header);
            DragHandle(Caption(header,"实时调校",titleFont,Paper,45,0,90,49));
            DragHandle(Caption(header,"v"+version,small,Dim,136,1,110,48));
            DragHandle(Caption(header,"F12  收起",small,Dim,299,1,68,48));
            var close=ButtonAt(header,"×",369,9,30,30,hidePanel);
            close.Font=titleFont; close.AccessibleName="隐藏面板";

            showA=ButtonAt(this,"A   对照",16,50,100,34,delegate { Preview(true); });
            showB=ButtonAt(this,"B   调整",121,50,100,34,delegate { Preview(false); });
            freeze=new CheckBox { Text="定格画面", Checked=true, AutoSize=false, UseVisualStyleBackColor=false,
                ForeColor=Paper, BackColor=Ink, CheckAlign=ContentAlignment.MiddleLeft, Cursor=Cursors.Hand };
            Place(this,freeze,302,50,99,34);
            tips.SetToolTip(freeze,"只定格当前预览，不写入预设");
            snapshot=ButtonAt(this,"将当前设为 A",16,94,123,28,Remember);
            ButtonAt(this,"重置 B",145,94,76,28,ResetB);
            count=Caption(this,"",small,Dim,225,94,175,28);
            count.TextAlign=ContentAlignment.MiddleRight;
            list=new Strip { BackColor=Deck,AutoScroll=true,TabStop=false };
            Place(this,list,1,132,414,h-207);
            rows=new Tuner[axes.Length];
            list.SuspendLayout();
            int available=list.ClientSize.Width-D(30)-SystemInformation.VerticalScrollBarWidth;
            for (int i=0;i<axes.Length;i++) {
                var row=new Tuner(this,i);
                row.SetBounds(D(15),D(i*58),available,D(58));
                list.Controls.Add(row);
                rows[i]=row;
            }
            list.AutoScrollMinSize=new Size(0,D(axes.Length*58));
            list.ResumeLayout();
            ButtonAt(this,"保存本机",16,h-65,89,32,delegate { Save(folder); }).Chosen=true;
            ButtonAt(this,"读取",111,h-65,66,32,delegate { LoadSlot(folder); });
            ButtonAt(this,"导入 JSON",183,h-65,103,32,delegate { PickFile(false); });
            ButtonAt(this,"另存 JSON",292,h-65,108,32,delegate { PickFile(true); });
            status=Caption(this,"",small,Dim,15,h-30,386,26);
            tips.InitialDelay=500;
            ResumeLayout(false);
            // The launcher may place us on a smaller monitor after construction.
            // Keep the command rows in view and shrink only the scrolling strip.
            list.Anchor=AnchorStyles.Left|AnchorStyles.Top|AnchorStyles.Bottom;
            foreach (Control c in Controls)
                if (c.Top>=list.Bottom) c.Anchor=AnchorStyles.Left|AnchorStyles.Bottom;
            list.SizeChanged += delegate {
                foreach (var row in rows) if (row.ContainsFocus) {list.ScrollControlIntoView(row);break;}
            };
            RefreshValues();
            Note("拖动滑块或输入数值。按 Tab 切换，方向键微调。",false);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            using (var pen=new Pen(Rim)) e.Graphics.DrawRectangle(pen,0,0,ClientSize.Width-1,ClientSize.Height-1);
        }
        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            if (e.CloseReason==CloseReason.UserClosing) { e.Cancel=true; hidePanel(); }
            base.OnFormClosing(e);
        }
        protected override void Dispose(bool disposing)
        {
            if (disposing) {
                tips.Dispose();
                if (small!=null) small.Dispose();
                if (strong!=null) strong.Dispose();
                if (titleFont!=null) titleFont.Dispose();
                if (digits!=null) digits.Dispose();
            }
            base.Dispose(disposing);
        }
        void Note(string message,bool error)
        {
            status.ForeColor=error ? Hex(0xFFC789) : Dim;
            status.Text=message;
            tips.SetToolTip(status,message);
        }
        void Guard(Action fn)
        {
            try { fn(); }
            catch (Exception ex) {
                RefreshValues();
                Note(ex is InvalidDataException ? ex.Message :
                     ex is FileNotFoundException || ex is DirectoryNotFoundException ? "还没有本机预设，请先保存。" :
                     ex is UnauthorizedAccessException || ex is IOException ? "读写失败，请检查路径和文件权限。" :
                     "操作未完成，已保留原设置。",true);
            }
        }
        void RefreshValues()
        {
            painting=true;
            try {
                showA.Chosen=comparing; showB.Chosen=!comparing; snapshot.Enabled=!comparing;
                int changed=0;
                for (int i=0;i<axes.Length;i++) {
                    if (a[i]!=b[i]) changed++;
                    rows[i].PaintValue((comparing?a:b)[i],a[i],comparing);
                }
                count.Text=comparing ? "A 只读 · 返回 B 可调整" :
                    changed==0 ? "A 与 B 相同" : "与 A 相差 "+changed+" 项";
            } finally { painting=false; }
        }
        float[] Floats(int[] values)
        {
            float[] result=new float[axes.Length];
            for (int i=0;i<result.Length;i++) result[i]=(float)axes[i].Value(values[i]);
            return result;
        }
        void Commit(int[] nextA,int[] nextB,bool asA,string message)
        {
            try { apply(Floats(asA?nextA:nextB)); }
            catch {
                try { apply(Floats(comparing?a:b)); } catch {}
                RefreshValues();
                throw;
            }
            a=nextA; b=nextB; comparing=asA;
            RefreshValues();
            Note(message,false);
        }
        void Adjust(int index,int value)
        {
            if (painting || comparing || b[index]==value) return;
            int[] next=(int[])b.Clone();
            next[index]=value;
            Axis axis=axes[index];
            Commit(a,next,false,axis.Caption+"   "+axis.Measure(value)+"      A   "+axis.Measure(a[index]));
        }
        void Preview(bool asA)
        {
            Commit(a,b,asA,asA?"正在对照 A，B 的调整已保留。":"已返回 B，可以继续调整。");
        }
        void Remember()
        {
            if (comparing) return;
            a=(int[])b.Clone();
            RefreshValues();
            Note("已将当前 B 设为对照 A。",false);
        }
        void ResetB()
        {
            Commit(a,(int[])defaults.Clone(),false,"B 已恢复默认，A 与本机预设保留。");
        }

        sealed class KeyButton : Button
        {
            bool over,chosen;
            public bool Chosen { set { if (chosen!=value) { chosen=value; Invalidate(); } } }
            public KeyButton()
            {
                SetStyle(ControlStyles.UserPaint|ControlStyles.AllPaintingInWmPaint|ControlStyles.OptimizedDoubleBuffer,true);
                FlatStyle=FlatStyle.Flat; FlatAppearance.BorderSize=0;
            }
            protected override void OnMouseEnter(EventArgs e) { over=true; Invalidate(); base.OnMouseEnter(e); }
            protected override void OnMouseLeave(EventArgs e) { over=false; Invalidate(); base.OnMouseLeave(e); }
            protected override void OnPaint(PaintEventArgs e)
            {
                var g=e.Graphics;
                g.SmoothingMode=SmoothingMode.AntiAlias;
                int r=Math.Max(4,Height/3);
                using (var shape=new GraphicsPath()) {
                    shape.AddArc(1,1,r,r,180,90); shape.AddArc(Width-r-2,1,r,r,270,90);
                    shape.AddArc(Width-r-2,Height-r-2,r,r,0,90); shape.AddArc(1,Height-r-2,r,r,90,90);
                    shape.CloseFigure();
                    Color fill=chosen ? (over?Hex(0x9FE5FF):Sky) : (over&&Enabled?Hex(0x274663):Hex(0x192C43));
                    using (var brush=new SolidBrush(fill)) g.FillPath(brush,shape);
                    using (var pen=new Pen(Focused?Paper:chosen?fill:over?Sky:Rim,Focused?2:1)) g.DrawPath(pen,shape);
                }
                TextRenderer.DrawText(g,Text,Font,ClientRectangle,!Enabled?Dim:chosen?Ink:Paper,
                    TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter|TextFormatFlags.NoPrefix);
            }
        }

        sealed class Strip : Panel
        {
            public Strip() { DoubleBuffered=true; }
            [System.Runtime.InteropServices.DllImport("uxtheme.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)]
            static extern int SetWindowTheme(IntPtr window,string app,string id);
            protected override void OnHandleCreated(EventArgs e)
            {
                base.OnHandleCreated(e);
                if (!SystemInformation.HighContrast) SetWindowTheme(Handle,"DarkMode_Explorer",null);
            }
        }
        sealed class Tuner : Control
        {
            readonly DirectorPanel owner;
            readonly int index;
            readonly Axis axis;
            readonly TextBox number;
            int value, reference;
            bool readOnly,dragging;
            int D(int n) { return owner.D(n); }
            public Tuner(DirectorPanel owner,int index)
            {
                this.owner=owner; this.index=index; axis=owner.axes[index];
                DoubleBuffered=true;
                TabStop=true; AccessibleName=axis.Caption; AccessibleRole=AccessibleRole.Slider;
                AccessibleDescription=axis.Measure(0)+" — "+axis.Measure(axis.End);
                BackColor=Deck;
                number=new TextBox { Font=owner.digits, BorderStyle=BorderStyle.None,ForeColor=Sky,
                    BackColor=Ink, TextAlign=HorizontalAlignment.Right, MaxLength=18, AccessibleName=axis.Caption+" 数值" };
                Controls.Add(number);
                number.Enter += delegate { number.SelectAll(); Invalidate(); };
                number.Leave += delegate { FinishEdit(); Invalidate(); };
                number.KeyDown += delegate(object sender,KeyEventArgs e) {
                    if (e.KeyCode==Keys.Enter) { e.SuppressKeyPress=true; FinishEdit(); number.SelectAll(); }
                    else if (e.KeyCode==Keys.Up || e.KeyCode==Keys.Down) {
                        e.SuppressKeyPress=true; FinishEdit(); Nudge(e.KeyCode==Keys.Up?1:-1);
                        number.SelectAll();
                    }
                };
                owner.tips.SetToolTip(this,axis.Caption+"    "+AccessibleDescription+"    步长 "+axis.Step.ToString(Inv));
                owner.tips.SetToolTip(number,"输入数值后按 Enter");
            }
            public void PaintValue(int tick,int compare,bool locked)
            {
                value=tick; reference=compare; readOnly=locked;
                if (number.Text!=axis.Format(value)) number.Text=axis.Format(value);
                number.ReadOnly=locked; number.TabStop=!locked;
                number.ForeColor=locked?Dim:Sky;
                Invalidate();
            }
            public void EnterNumber(string text) { number.Text=text; FinishEdit(); }
            void FinishEdit()
            {
                if (owner.painting || readOnly) return;
                owner.Guard(delegate {
                    decimal entered;
                    if (!decimal.TryParse(number.Text.Trim().Replace(',','.').Replace('−','-'),
                        NumberStyles.AllowDecimalPoint|NumberStyles.AllowLeadingSign,Inv,out entered))
                        throw new InvalidDataException("请输入有效数字。");
                    decimal clamped=Math.Min(axis.High,Math.Max(axis.Low,entered));
                    // Leaving an imported value untouched must not snap it.
                    if (entered==axis.Value(value)) { number.Text=axis.Format(value); return; }
                    int tick=(int)Math.Round((clamped-axis.Low)/axis.Step,MidpointRounding.AwayFromZero);
                    owner.Adjust(index,tick);
                    number.Text=axis.Format(value);
                    if (axis.Value(value)!=entered) owner.Note(axis.Caption+" 已吸附到可用值 "+number.Text+" "+axis.Unit,false);
                });
            }
            protected override void OnResize(EventArgs e)
            {
                base.OnResize(e);
                if (number!=null) number.SetBounds(Width-D(axis.Unit=="f/"?87:107),D(17)-number.PreferredHeight/2,
                    D(axis.Unit=="f/"?41:61),number.PreferredHeight);
            }
            int Pixel(int tick)
            {
                return D(9)+(int)Math.Round((Width-D(9)*2)*(double)axis.Position(tick)/axis.End);
            }
            public void Slide(int x)
            {
                if (readOnly) return;
                int next=(int)Math.Round((x-D(9))*(double)axis.End/Math.Max(1,Width-2*D(9)));
                owner.Guard(delegate {owner.Adjust(index,Math.Max(0,Math.Min(axis.End,next)));});
            }
            public void Nudge(int offset)
            {
                if (readOnly || offset==0) return;
                decimal position=axis.Position(value);
                int start=(int)(offset>0 ? Math.Floor(position) : Math.Ceiling(position));
                owner.Guard(delegate {owner.Adjust(index,Math.Max(0,Math.Min(axis.End,start+offset)));});
            }
            protected override bool IsInputKey(Keys key)
            {
                switch (key & Keys.KeyCode) {
                    case Keys.Up: case Keys.Down: case Keys.Left: case Keys.Right:
                    case Keys.Home: case Keys.End: case Keys.PageUp: case Keys.PageDown:return true;
                }
                return base.IsInputKey(key);
            }
            protected override void OnKeyDown(KeyEventArgs e)
            {
                int jump=Math.Max(1,axis.End/10);
                switch (e.KeyCode) {
                    case Keys.Up: case Keys.Right:Nudge(1);break;
                    case Keys.Down: case Keys.Left:Nudge(-1);break;
                    case Keys.Home:Nudge(-axis.End);break;
                    case Keys.End:Nudge(axis.End);break;
                    case Keys.PageUp:Nudge(jump);break;
                    case Keys.PageDown:Nudge(-jump);break;
                    case Keys.Enter:if (!readOnly) number.Focus();break;
                    default:base.OnKeyDown(e);return;
                }
                e.Handled=true;
            }
            protected override void OnMouseDown(MouseEventArgs e)
            {
                base.OnMouseDown(e);
                if (e.Button!=MouseButtons.Left || readOnly) return;
                if (e.Y<D(31)) { if (e.X>Width-D(114)) number.Focus(); return; }
                Focus(); dragging=true; Capture=true; Slide(e.X);
            }
            protected override void OnMouseCaptureChanged(EventArgs e)
            {
                if (!Capture) dragging=false;
                base.OnMouseCaptureChanged(e);
            }
            protected override void OnMouseUp(MouseEventArgs e) { Capture=false; base.OnMouseUp(e); }
            protected override void OnMouseMove(MouseEventArgs e)
            {
                base.OnMouseMove(e);
                Cursor=!readOnly && e.Y>=D(31)?Cursors.Hand:Cursors.Default;
                if (dragging && Capture && (e.Button&MouseButtons.Left)!=0) Slide(e.X);
            }
            protected override void OnGotFocus(EventArgs e)
            {
                base.OnGotFocus(e);
                if (Parent!=null) owner.list.ScrollControlIntoView(this);
                Invalidate();
            }
            protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
            protected override void OnPaint(PaintEventArgs e)
            {
                Graphics g=e.Graphics;
                g.SmoothingMode=SmoothingMode.AntiAlias;
                var textFlags=TextFormatFlags.VerticalCenter|TextFormatFlags.NoPrefix|TextFormatFlags.EndEllipsis;
                TextRenderer.DrawText(g,axis.Caption,owner.strong,new Rectangle(0,D(1),Width-D(120),D(31)),
                    value!=reference?Sky:Paper,textFlags);
                var rect=new Rectangle(Width-D(114),D(5),D(74),D(24));
                using (var bg=new SolidBrush(Ink)) g.FillRectangle(bg,rect);
                using (var edge=new Pen(number.Focused?Sky:Rim)) g.DrawRectangle(edge,rect);
                TextRenderer.DrawText(g,axis.Unit,owner.small,new Rectangle(Width-D(axis.Unit=="f/"?110:36),D(1),D(36),D(31)),Dim,textFlags);
                int y=D(42),x=Pixel(value),radius=D(6);
                using (var pen=new Pen(Rim,D(4))) {
                    pen.StartCap=pen.EndCap=LineCap.Round;
                    g.DrawLine(pen,Pixel(0),y,Pixel(axis.End),y);
                    pen.Color=readOnly?Dim:Blue;
                    if (value!=0) g.DrawLine(pen,Pixel(0),y,x,y);
                    pen.Width=1;pen.Color=Rim;
                    g.DrawLine(pen,0,Height-1,Width,Height-1);
                    pen.Color=Dim;pen.Width=Math.Max(1,D(2));
                    g.DrawLine(pen,Pixel(reference),y-D(4),Pixel(reference),y+D(4));
                    if (Focused) { pen.Color=Paper; g.DrawEllipse(pen,x-D(9),y-D(9),2*D(9),2*D(9)); }
                }
                using (var knob=new SolidBrush(readOnly?Dim:Sky)) g.FillEllipse(knob,x-radius,y-radius,2*radius,2*radius);
            }
        }

        protected override bool ProcessCmdKey(ref Message msg, Keys keyData)
        {
            // Keyboard commands do not naturally move focus as a button does.
            if (keyData==(Keys.Control|Keys.S) || keyData==(Keys.Control|Keys.Shift|Keys.S) ||
                keyData==(Keys.Alt|Keys.A) || keyData==(Keys.Alt|Keys.B))
                foreach (var row in rows) if (row.ContainsFocus) {row.Focus();break;}
            switch (keyData) {
                case Keys.Control|Keys.S: Guard(delegate {Save(folder);}); return true;
                case Keys.Control|Keys.O: Guard(delegate {PickFile(false);}); return true;
                case Keys.Control|Keys.Shift|Keys.S: Guard(delegate {PickFile(true);});return true;
                case Keys.Alt|Keys.A: Guard(delegate {Preview(true);});return true;
                case Keys.Alt|Keys.B: Guard(delegate {Preview(false);});return true;
            }
            return base.ProcessCmdKey(ref msg,keyData);
        }

        // Presets contain just the visible set. A separate local slot stores
        // both sets so importing a preset can never overwrite the reference.
        const string Portable="live-controls/1", Session="MiniPower.Director/session/1";
        const string SlotName="comparison.json";
        const int Limit=65536;
        static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
        string Values(int[] values)
        {
            var entries=new string[axes.Length];
            for (int i=0;i<axes.Length;i++)
                entries[i]="    \""+axes[i].Name+"\": "+axes[i].Format(values[i]);
            return "{\n"+String.Join(",\n",entries)+"\n  }";
        }
        string Serialize(bool both)
        {
            return "{\n  \"format\": \""+(both?Session:Portable)+"\",\n  \"id\": \""+identity+"\",\n  "+
                (both?"\"a\": "+Values(a)+",\n  \"b\": "+Values(b):
                      "\"values\": "+Values(comparing?a:b))+"\n}\n";
        }

        // Accept only this two-level JSON schema. The stock .NET Framework
        // JavaScriptSerializer also accepts loose syntax and duplicate keys.
        // Our identifiers are ASCII literals, with no escapes or type data.
        sealed class PresetReader
        {
            static readonly Regex Number=new Regex(@"\G-?(?:0|[1-9][0-9]{0,14})(?:\.[0-9]{1,12})?(?:[eE][+-]?[0-9]{1,2})?");
            readonly Axis[] axes;
            readonly string text;
            int pos, fieldCount;
            public bool Migrated { get { return fieldCount<axes.Length; } }
            public PresetReader(string json,Axis[] axes)
            {
                if (String.IsNullOrEmpty(json) || json.Length>Limit)
                    throw new InvalidDataException("文件为空或超过 64 KB。");
                this.axes=axes; text=json;
            }
            static void Check(bool ok)
            {
                if (!ok) throw new InvalidDataException("JSON 格式错误、参数不全或存在重复项。");
            }
            void Space()
            {
                while (pos<text.Length && " \t\r\n".IndexOf(text[pos])>=0) pos++;
            }
            bool Take(char c)
            {
                Space();
                if (pos>=text.Length || text[pos]!=c) return false;
                pos++;return true;
            }
            string Token()
            {
                Check(Take('"'));
                int end=text.IndexOf('"',pos);
                Check(end>=pos && end-pos<=128);
                string value=text.Substring(pos,end-pos);
                pos=end+1;
                return value;
            }
            decimal Scalar()
            {
                Space();
                var m=Number.Match(text,pos);
                Check(m.Success);
                string literal=m.Value;
                pos+=literal.Length;
                // Reject values that decimal would silently round to zero
                // or to an allowed step during a very small exponent shift.
                int marker=literal.IndexOfAny(new[]{'e','E'});
                if (marker>=0) {
                    int dot=literal.IndexOf('.');
                    int scale=(dot<0?0:marker-dot-1)-int.Parse(literal.Substring(marker+1),Inv);
                    Check(scale<=28);
                }
                decimal result;
                Check(decimal.TryParse(literal,NumberStyles.Float,Inv,out result));
                return result;
            }
            int[] ReadValues()
            {
                Check(Take('{'));
                var values=new int[axes.Length];
                var seen=new bool[axes.Length];
                int count=0;
                while (!Take('}')) {
                    if (count!=0) Check(Take(','));
                    string name=Token();
                    int index=Array.FindIndex(axes,x=>x.Name==name);
                    Check(index>=0 && !seen[index] && Take(':'));
                    seen[index]=true;
                    values[index]=axes[index].Tick(Scalar());
                    count++;
                }
                // Both banks in a session must use the same complete schema.
                // The original 19 fields predate all three grading controls.
                // The 21-field revision added both shadow controls together.
                Check(fieldCount==0 || fieldCount==count);
                fieldCount=count;
                if (Migrated) {
                    Check(axes.Length==22 && (count==19 || count==21));
                    for (int i=0;i<axes.Length;i++) {
                        if (seen[i]) continue;
                        string name=axes[i].Name;
                        Check(name=="HighlightLocal" || (count==19 && (name=="ShadowGamma" || name=="ShadowLocal")));
                        values[i]=axes[i].Tick(1m);
                    }
                }
                return values;
            }
            public void Read(bool both,string id,out int[] first,out int[] second)
            {
                first=second=null;
                Check(Take('{'));
                var seen=new HashSet<string>(StringComparer.Ordinal);
                for (int i=0;i<(both?4:3);i++) {
                    if (i!=0) Check(Take(','));
                    string key=Token();
                    Check(seen.Add(key) && Take(':'));
                    if (key=="format") Check(Token()==(both?Session:Portable));
                    else if (key=="id") {
                        if (Token()!=id) throw new InvalidDataException("预设与当前项目或版本不一致。");
                    }
                    else if (both && key=="a") first=ReadValues();
                    else if (key==(both?"b":"values")) second=ReadValues();
                    else Check(false);
                }
                Check(Take('}'));
                Space();
                Check(pos==text.Length && second!=null && (!both || first!=null));
            }
        }

        static string LocalJson(string file)
        {
            if (String.IsNullOrWhiteSpace(file) || !Regex.IsMatch(file,@"\A[A-Za-z]:[\\/]") ||
                file.IndexOf(':',2)>=0 || !String.Equals(Path.GetExtension(file),".json",StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("请选择本机的 JSON 文件。");
            string full=Path.GetFullPath(file);
            var drive=new DriveInfo(Path.GetPathRoot(full));
            if (drive.DriveType!=DriveType.Fixed && drive.DriveType!=DriveType.Removable &&
                drive.DriveType!=DriveType.Ram)
                throw new InvalidDataException("只支持本机文件。");
            for (string part=full;!String.IsNullOrEmpty(part);part=Path.GetDirectoryName(part))
                if ((File.Exists(part)||Directory.Exists(part)) && (File.GetAttributes(part)&FileAttributes.ReparsePoint)!=0)
                    throw new InvalidDataException("请选择本机文件，不能使用链接。");
            return full;
        }
        static string ReadFile(string file)
        {
            using (var stream=new FileStream(LocalJson(file),FileMode.Open,FileAccess.Read,FileShare.Read)) {
                if (stream.Length>Limit) throw new InvalidDataException("预设文件超过 64 KB。");
                byte[] bytes=new byte[(int)stream.Length];
                int n=0;
                while (n<bytes.Length) {
                    int step=stream.Read(bytes,n,bytes.Length-n);
                    if (step==0) throw new EndOfStreamException();
                    n+=step;
                }
                try { return Utf8.GetString(bytes).TrimStart('\uFEFF'); }
                catch (DecoderFallbackException) { throw new InvalidDataException("请使用 UTF-8 编码的 JSON 文件。"); }
            }
        }
        static void WriteFile(string file,string json)
        {
            string target=LocalJson(file);
            string parent=Path.GetDirectoryName(target);
            if (Utf8.GetByteCount(json)>Limit) throw new InvalidDataException("参数文件超过 64 KB。");
            Directory.CreateDirectory(parent);
            string temp=Path.Combine(parent,Guid.NewGuid().ToString("N")+".tmp");
            try {
                using (var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)) {
                    byte[] data=Utf8.GetBytes(json);
                    stream.Write(data,0,data.Length);stream.Flush(true);
                }
                if (File.Exists(target)) File.Replace(temp,target,null);
                else File.Move(temp,target);
            } finally { if (File.Exists(temp)) File.Delete(temp); }
        }
        void Restore(string text,bool both)
        {
            int[] first,second;
            var reader=new PresetReader(text,axes);
            reader.Read(both,identity,out first,out second);
            string message=both?"已读取本机 A 和 B，正在调整 B。":"已导入到 B，A 保持不变。";
            if (reader.Migrated) message+="旧版缺少的调色参数已补为 1。";
            Commit(both?first:a,second,false,message);
        }
        void Save(string root)
        {
            WriteFile(Path.Combine(root,SlotName),Serialize(true));
            Note("已将 A 和 B 保存到本机，按「读取」恢复。",false);
        }
        void LoadSlot(string root) { Restore(ReadFile(Path.Combine(root,SlotName)),true); }
        void Import(string path) { Restore(ReadFile(path),false); }
        void Export(string path)
        {
            if (String.Equals(Path.GetFullPath(path),Path.Combine(folder,SlotName),StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("请另选文件名，保留本机 A/B 预设。");
            WriteFile(path,Serialize(false));
            Note("已导出 "+(comparing?"A":"B")+"   "+Path.GetFileName(path),false);
        }
        void PickFile(bool export)
        {
            using (FileDialog dialog=export?(FileDialog)new SaveFileDialog {OverwritePrompt=true,
                FileName="MiniPower-"+(comparing?"A":"B")+".json"}:
                new OpenFileDialog {CheckFileExists=true,Multiselect=false}) {
                dialog.Title=export?"另存当前画面参数":"将预设导入 B";
                dialog.Filter="JSON 预设 (*.json)|*.json";
                dialog.DefaultExt="json"; dialog.AddExtension=true; dialog.RestoreDirectory=true;
                dialog.DereferenceLinks=false;
                if (Directory.Exists(folder)) dialog.InitialDirectory=folder;
                if (dialog.ShowDialog(this)!=DialogResult.OK) return;
                if (export) Export(dialog.FileName); else Import(dialog.FileName);
            }
        }

        static void Expect(bool ok,string step)
        {
            if (!ok) throw new InvalidOperationException("DirectorPanel test failed: "+step);
        }

        void CheckLegacyPresets()
        {
            if (axes.Length!=22) return;
            int gain=Array.FindIndex(axes,x=>x.Name=="SunGain");
            int width=Array.FindIndex(axes,x=>x.Name=="SunWidth");
            foreach (int size in new[]{19,21}) {
                var expected=(int[])defaults.Clone();
                expected[gain]=axes[gain].Tick(.72m);
                expected[width]=axes[width].Tick(1.60m);
                var entries=new List<string>();
                for (int i=0;i<axes.Length;i++) {
                    string key=axes[i].Name;
                    if (key=="HighlightLocal" || (size==19 && (key=="ShadowGamma" || key=="ShadowLocal")))
                        expected[i]=axes[i].Tick(1m);
                    else entries.Add("\""+key+"\":"+axes[i].Format(expected[i]));
                }
                string values="{"+String.Join(",",entries)+"}";
                string prefix="{\"id\":\""+identity+"\",\"format\":\"";
                int[] reference=a;
                Restore(prefix+Portable+"\",\"values\":"+values+"}",false);
                Expect(a==reference && b.SequenceEqual(expected),"legacy B "+size);
                Restore(prefix+Session+"\",\"a\":"+values+",\"b\":"+values+"}",true);
                rows[gain].EnterNumber("0.72");
                rows[width].EnterNumber("1.60");
                Restore(Serialize(true),true);
                Expect(a.SequenceEqual(expected) && b.SequenceEqual(expected),"legacy A/B roundtrip "+size);
                rows[gain].Nudge(1);
                rows[width].Nudge(-1);
                Expect(axes[gain].Value(b[gain])==.75m && axes[width].Value(b[width])==1.585m,"legacy nudge");
            }
        }

        // Exercise the same controls and file operations as the live window.
        // No real preset path, file picker, game callback or network is used.
        public string SelfTest()
        {
            var oldApply=apply;
            int[] oldA=a,oldB=b;
            bool oldView=comparing,oldFreeze=Freeze;
            string oldNote=status.Text;
            var oldColor=status.ForeColor;
            var scratch=Path.Combine(Path.GetTempPath(),"MiniPower-Panel-"+Guid.NewGuid().ToString("N"));
            var preset=Path.Combine(scratch,"picture.json");
            var invalid=Path.Combine(scratch,"invalid.json");
            int calls=0;
            float[] sent=null;
            try {
                apply=delegate(float[] data) { sent=data; calls++; };
                Commit(defaults,defaults,false,"");
                for (int i=0;i<rows.Length;i++) {
                    var r=rows[i]; var x=axes[i];
                    r.Slide(0); Expect(b[i]==0 && sent[i]==(float)x.Low,"min "+x.Name);
                    r.Nudge(1); Expect(b[i]==1 && sent[i]==(float)x.Value(1),"step "+x.Name);
                    r.Slide(r.Width); Expect(b[i]==x.End && sent[i]==(float)x.High,"max "+x.Name);
                    r.EnterNumber(x.Format(0)); Expect(b[i]==0,"number "+x.Name);
                    r.EnterNumber(x.Format(x.Initial));
                    Expect(b.SequenceEqual(defaults),"adjacent controls "+x.Name);
                }
                var item=rows[0]; int high=axes[0].End;
                int changed=defaults[0]==0 ? high:0;
                item.Slide(changed==0?0:item.Width);
                Remember(); ResetB();
                Expect(a[0]==changed && b.SequenceEqual(defaults),"reference and reset");
                Preview(true);
                item.Nudge(changed==0?1:-1);
                Expect(comparing && b.SequenceEqual(defaults) && sent[0]==(float)axes[0].Value(changed),"read-only A");
                Export(preset);
                string json=ReadFile(preset);
                Expect(!json.Contains("Freeze") && !json.Contains("freeze"),"freeze was persisted");
                Preview(false);
                Expect(sent.SequenceEqual(Floats(defaults)),"return to B");
                Remember(); Import(preset);
                Expect(!comparing && a.SequenceEqual(defaults) && b[0]==changed,"portable restore");
                Save(scratch); Save(scratch);
                Remember(); ResetB();
                freeze.Checked=!oldFreeze;
                LoadSlot(scratch);
                Expect(a.SequenceEqual(defaults) && b[0]==changed && Freeze!=oldFreeze,"local restore");
                int accepted=calls;
                string key="\""+axes[0].Name+"\": ";
                string field=key+axes[0].Format(changed);
                string[] malformed={
                    "",json+" null",json.Replace(identity,identity+".old"),json.Replace(Portable,"other"),
                    json.Replace("\"values\"","\"other\""),json.Replace("\"values\":","\"id\":\""+identity+"\",\"values\":"),
                    json.Replace(key,"\"bad key\": "),json.Replace(field,field+", "+field),
                    json.Replace(field,key+"true"),json.Replace(field,key+"NaN"),
                    json.Replace(field,key+"\"1\""),json.Replace(field,key+"1e-99"),
                    json.Replace(field,key+(axes[0].High+axes[0].Step).ToString(Inv)),
                    json.Replace(field,key+(axes[0].Low+axes[0].Step/2).ToString(Inv)),
                    "{\"format\":\""+Portable+"\",\"id\":\""+identity+"\",\"values\":{}}"
                };
                foreach (string broken in malformed) {
                    WriteFile(invalid,broken);
                    bool rejected=false;
                    try { Import(invalid); } catch (InvalidDataException) { rejected=true; }
                    Expect(rejected && calls==accepted && b[0]==changed && a.SequenceEqual(defaults),"invalid preset");
                }
                File.WriteAllBytes(invalid,new byte[Limit+1]);
                bool oversize=false;
                try { Import(invalid); } catch (InvalidDataException) { oversize=true; }
                Expect(oversize && calls==accepted,"size limit");
                CheckLegacyPresets();
                return "PASS";
            } finally {
                apply=oldApply; a=oldA; b=oldB; comparing=oldView; freeze.Checked=oldFreeze;
                RefreshValues(); Note(oldNote,false);status.ForeColor=oldColor;
                if (Directory.Exists(scratch)) {
                    foreach (var file in new[]{invalid,preset,Path.Combine(scratch,SlotName)})
                        if (File.Exists(file)) File.Delete(file);
                    Directory.Delete(scratch);
                }
            }
        }
    }
}

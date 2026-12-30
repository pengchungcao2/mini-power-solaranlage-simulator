# Read-only. Measure stored sRGB code values, not radiometric light.
# Example: & ./work/capture/Measure-Scene.ps1 -Files $paths | ConvertTo-Json
# Coordinates use integer pixel positions, left/top inclusive, right/bottom exclusive.
# In Auto, only a UI score frame (04-score.png) receives the confetti mask.
param(
    [Parameter(Mandatory=$true)][string[]]$Files,
    [ValidateSet('Auto','Off','Klassik','Wohnlicht')][string]$Confetti='Auto'
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
if (-not ('SolarSceneQA.Reader' -as [type])) {
Add-Type -TypeDefinition @'
using System;
namespace SolarSceneQA {
    public class Sample {
        readonly int[] hist = new int[25501];
        long ysum, red, blue;
        double saturation;
        public int N;
        public void Add(int r,int g,int b) {
            int y=2126*r+7152*g+722*b;
            int hi=Math.Max(r,Math.Max(g,b)), lo=Math.Min(r,Math.Min(g,b));
            N++;
            hist[(y+50)/100]++;
            ysum+=y; red+=r; blue+=b;
            if(hi>0) saturation+=255.0*(hi-lo)/hi;
        }
        public double Y {get {return ysum/(10000.0*N);}}
        public double S {get {return saturation/N;}}
        public double R {get {return (double)red/N;}}
        public double B {get {return (double)blue/N;}}
        public double Quantile(int percent) {
            int sum=0;
            for(int i=0;i<hist.Length;i++) {
                sum+=hist[i];
                if(100L*sum>=(long)percent*N) return i/100.0;
            }
            throw new InvalidOperationException("Empty histogram");
        }
    }
    public class Reader {
        public readonly Sample Scene=new Sample(), Full=new Sample(), Lit=new Sample(), Shade=new Sample();
        public string Palette="Off";
        public int Excluded;
        static int X(int pos,int width) {return (pos*width+1919)/1920;}
        static int Y(int pos,int height) {return (pos*height+1079)/1080;}
        static int RGB(byte[] buf,int pixel) {
            int i=pixel*4;
            return (buf[i+2]<<16)|(buf[i+1]<<8)|buf[i];
        }
        // SolarHUD.cpp ASolarHUD::Celebrate uses Mint/Gold/0x50c5f7/Snow.
        static int PaletteIndex(int rgb) {
            switch(rgb) {
                case 0x00a9ed:case 0x81ddff:case 0xf4fbff:return 1;
                case 0x00a8ea:case 0x0077b8:case 0x16242e:return 2;
                case 0x50c5f7:return 3;
                default:return 0;
            }
        }
        public Reader(byte[] pixels,int w,int h,int shot,string mode) {
            int left=X(shot==2?704:shot==4?1088:612,w), right=X(shot==2?1920:shot==4?1612:1860,w);
            int top=Y(shot==2?0:shot==4?448:200,h), bottom=Y(shot==2?904:shot==4?960:840,h);
            int cutX=X(1320,w),cutY=Y(630,h);
            int litX=X(944,w), litEnd=X(1004,w), litY=Y(510,h), litBottom=Y(570,h);
            int shX=X(796,w), shEnd=X(817,w), shY=Y(478,h), shBottom=Y(520,h);
            bool[] exclude=null;
            if(shot==4 && mode!="Off") {
                int[] hits=new int[4];
                int l=Math.Max(0,left-2),t=Math.Max(0,top-2),r=Math.Min(w,right+2),b=Math.Min(h,bottom+2);
                for(int y=t;y<b;y++)for(int x=l;x<r;x++) hits[PaletteIndex(RGB(pixels,y*w+x))]++;
                if(mode=="Auto") mode=hits[1]>hits[2]?"Klassik":"Wohnlicht";
                Palette=mode;
                int selected=mode=="Klassik"?1:2;
                exclude=new bool[w*h];
                for(int y=t;y<b;y++)for(int x=l;x<r;x++) {
                    if((PaletteIndex(RGB(pixels,y*w+x))&selected)==0) continue;
                    for(int j=Math.Max(top,y-2);j<Math.Min(bottom,y+3);j++)
                    for(int i=Math.Max(left,x-2);i<Math.Min(right,x+3);i++) exclude[j*w+i]=true;
                }
            }
            for(int y=0;y<h;y++)for(int x=0;x<w;x++) {
                int i=y*w+x,p=4*i;
                int r=pixels[p+2],g=pixels[p+1],b=pixels[p];
                Full.Add(r,g,b);
                if(x<left || x>=right || y<top || y>=bottom || (shot==2 && x>=cutX && y>=cutY))continue;
                if(exclude!=null && exclude[i]) {Excluded++;continue;}
                Scene.Add(r,g,b);
                if(shot!=2)continue;
                if(x>=litX && x<litEnd && y>=litY && y<litBottom) Lit.Add(r,g,b);
                if(x>=shX && x<shEnd && y>=shY && y<shBottom) Shade.Add(r,g,b);
            }
            if(Scene.N==0) throw new InvalidOperationException("Scene mask has no pixels");
        }
    }
}
'@
}
foreach ($file in $Files) {
    $item=Get-Item -LiteralPath $file
    if ($item.Extension -notin '.png','.jpg','.jpeg') {throw "Expected PNG or JPEG: $file"}
    if ($item.BaseName -notmatch '(?:^|[-_])(?:0|s)([245])(?:[-_]|$)') {throw "Unknown scene id: $file"}
    $view=[int]$Matches[1]
    $mode=$Confetti
    if ($mode -eq 'Auto' -and ($item.Extension -ne '.png' -or $item.BaseName -notmatch '(?:^|[-_])04-score(?:[-_]|$)')) {$mode='Off'}
    if ($mode -eq 'Klassik') {$mode='Klassik'} elseif ($mode -eq 'Wohnlicht') {$mode='Wohnlicht'} elseif ($mode -eq 'Auto') {$mode='Auto'} else {$mode='Off'}
    $img=[System.Drawing.Bitmap]::new($item.FullName)
    try {
        $w=$img.Width
        $h=$img.Height
        if ($w*9 -ne $h*16) {throw "Expected 16:9 image: $file"}
        $rect=[Drawing.Rectangle]::new(0,0,$w,$h)
        $lock=$img.LockBits($rect,[Drawing.Imaging.ImageLockMode]::ReadOnly,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
        try {
            $pixels=[byte[]]::new($w*$h*4)
            for ($line=0;$line -lt $h;$line++) {
                [Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($lock.Scan0,$lock.Stride*$line),$pixels,4*$w*$line,4*$w)
            }
        } finally {$img.UnlockBits($lock)}
    } finally {$img.Dispose()}
    $data=[SolarSceneQA.Reader]::new($pixels,$w,$h,$view,$mode)
    $row=[ordered]@{
        File=$item.FullName; View=$view; Width=$w; Height=$h
        Palette=$data.Palette; Excluded=$data.Excluded
    }
    foreach($prefix in '','Full') {
        $s=if($prefix){$data.Full}else{$data.Scene}
        $row[$prefix+'N']=$s.N
        $row[$prefix+'P05']=$s.Quantile(5)
        $row[$prefix+'P50']=$s.Quantile(50)
        $row[$prefix+'P95']=$s.Quantile(95)
        foreach($key in 'Y','S','R','B') {$row[$prefix+'Mean'+$key]=[Math]::Round($s.$key,4)}
    }
    # Tag-s2 is a reconstructed brick house. These fixed UE patches are
    # geometric reference values there, not a comparable white wall.
    $row['WallComparable']=$view -eq 2 -and $item.BaseName -notmatch '^tag-s2$'
    $row['WallLitY']=$null
    $row['WallShadeY']=$null
    $row['ShadeRatio']=$null
    if ($view -eq 2 -and $data.Lit.N -gt 0 -and $data.Shade.N -gt 0) {
        $row['WallLitY']=[Math]::Round($data.Lit.Y,4)
        $row['WallShadeY']=[Math]::Round($data.Shade.Y,4)
        if ($data.Lit.Y -gt 0) {$row['ShadeRatio']=[Math]::Round($data.Shade.Y/$data.Lit.Y,6)}
    }
    [pscustomobject]$row
}

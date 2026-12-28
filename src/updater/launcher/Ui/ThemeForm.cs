namespace MuLauncher.Ui;

/// <summary>A window without a system frame: dragged by its header, minimized from the taskbar, with a shadow.</summary>
internal abstract class ThemeForm : Form
{
    private const int WmNcHitTest = 0x84;
    private const int HitClient = 1;
    private const int HitCaption = 2;
    private const int WsMinimizeBox = 0x20000;
    private const int WsSysMenu = 0x80000;
    private const int CsDropShadow = 0x20000;

    protected ThemeForm()
    {
        FormBorderStyle = FormBorderStyle.None;
        MaximizeBox = false;
        BackColor = LauncherTheme.Panel;
        ForeColor = LauncherTheme.Text;
        DoubleBuffered = true;
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96f, 96f);
    }

    /// <summary>The part from the top that drags the window, at 100% scale.</summary>
    protected abstract int DragHeight { get; }

    protected override CreateParams CreateParams
    {
        get
        {
            var parameters = base.CreateParams;
            parameters.Style |= WsMinimizeBox | WsSysMenu;
            parameters.ClassStyle |= CsDropShadow;
            return parameters;
        }
    }

    protected Rectangle Scaled(int x, int y, int width, int height) =>
        new(LogicalToDeviceUnits(x), LogicalToDeviceUnits(y), LogicalToDeviceUnits(width), LogicalToDeviceUnits(height));

    protected void Place(Control control, int x, int y, int width, int height)
    {
        control.SetBounds(x, y, width, height);
        Controls.Add(control);
    }

    protected override void WndProc(ref Message m)
    {
        base.WndProc(ref m);
        if (m.Msg != WmNcHitTest || m.Result != HitClient)
        {
            return;
        }

        var position = m.LParam.ToInt64();
        var screen = new Point((short)(position & 0xFFFF), (short)((position >> 16) & 0xFFFF));
        if (PointToClient(screen).Y < LogicalToDeviceUnits(DragHeight))
        {
            m.Result = HitCaption;
        }
    }
}

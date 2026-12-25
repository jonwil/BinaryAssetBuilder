namespace BinaryAssetBuilder
{
	partial class SystemTrayForm
	{
		/// <summary>
		/// Required designer variable.
		/// </summary>
		private System.ComponentModel.IContainer components = null;

		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		/// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
		protected override void Dispose(bool disposing)
		{
			if (disposing && (components != null))
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}

		#region Windows Form Designer generated code

		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		private void InitializeComponent()
		{
			this.components = new System.ComponentModel.Container();
			System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(SystemTrayForm));
			this.systemTrayIcon = new System.Windows.Forms.NotifyIcon(this.components);
			this.systemTrayContextMenu = new System.Windows.Forms.ContextMenuStrip(this.components);
			this.exitToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
			this.systemTrayContextMenu.SuspendLayout();
			this.SuspendLayout();
			this.systemTrayIcon.BalloonTipIcon = System.Windows.Forms.ToolTipIcon.Info;
			this.systemTrayIcon.BalloonTipText = "BinaryAssetBuilder Background Process";
			this.systemTrayIcon.ContextMenuStrip = this.systemTrayContextMenu;
			this.systemTrayIcon.Icon = ((System.Drawing.Icon)(resources.GetObject("systemTrayIcon.Icon")));
			this.systemTrayIcon.Text = "BinaryAssetBuilder";
			this.systemTrayIcon.Visible = true;
			this.systemTrayContextMenu.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
			this.exitToolStripMenuItem});
			this.systemTrayContextMenu.Name = "systemTrayContextMenu";
			this.systemTrayContextMenu.Size = new System.Drawing.Size(104, 26);
			this.exitToolStripMenuItem.Name = "exitToolStripMenuItem";
			this.exitToolStripMenuItem.Size = new System.Drawing.Size(103, 22);
			this.exitToolStripMenuItem.Text = "Exit";
			this.exitToolStripMenuItem.Click += new System.EventHandler(this.exitToolStripMenuItem_Click);
			this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
			this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
			this.ClientSize = new System.Drawing.Size(292, 266);
			this.Name = "SystemTrayForm";
			this.ShowInTaskbar = false;
			this.Text = "SystemTrayForm";
			this.systemTrayContextMenu.ResumeLayout(false);
			this.ResumeLayout(false);
		}

		#endregion

		public System.Windows.Forms.NotifyIcon systemTrayIcon;
		private System.Windows.Forms.ContextMenuStrip systemTrayContextMenu;
		private System.Windows.Forms.ToolStripMenuItem exitToolStripMenuItem;
	}
}

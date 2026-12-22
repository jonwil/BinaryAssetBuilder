using System;
using System.Windows.Forms;

namespace BinaryAssetBuilder
{
	// The resident instance's only window: an icon in the notification area with an Exit command.
	public partial class SystemTrayForm : Form
	{
		public SystemTrayForm()
		{
			InitializeComponent();
			WindowState = FormWindowState.Minimized;
			Hide();
			Resize += SystemTrayForm_Resize;
			Move += SystemTrayForm_Move;
			Shown += SystemTrayForm_Shown;
		}

		private void SystemTrayForm_Shown(object sender, EventArgs e)
		{
			Hide();
		}

		private void SystemTrayForm_Move(object sender, EventArgs e)
		{
			Hide();
		}

		private void SystemTrayForm_Resize(object sender, EventArgs e)
		{
			Hide();
		}

		private void exitToolStripMenuItem_Click(object sender, EventArgs e)
		{
			Close();
		}
	}
}

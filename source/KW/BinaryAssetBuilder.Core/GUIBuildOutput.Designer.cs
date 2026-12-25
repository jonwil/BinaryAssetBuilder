namespace BinaryAssetBuilder.Core
{
	partial class GUIBuildOutput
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
			this.buildOutputText = new BinaryAssetBuilder.Core.NoScrollRichTextBox();
			this.saveOutputToFile = new System.Windows.Forms.CheckBox();
			this.linkContextMenu = new System.Windows.Forms.ContextMenu();
			this.openContainingFolder = new System.Windows.Forms.MenuItem();
			this.openWith = new System.Windows.Forms.MenuItem();
			this.SuspendLayout();
			this.buildOutputText.Anchor = ((System.Windows.Forms.AnchorStyles)((((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Bottom) | System.Windows.Forms.AnchorStyles.Left) | System.Windows.Forms.AnchorStyles.Right)));
			this.buildOutputText.Font = new System.Drawing.Font("Courier New", 8.25F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
			this.buildOutputText.Location = new System.Drawing.Point(12, 12);
			this.buildOutputText.Name = "buildOutputText";
			this.buildOutputText.ReadOnly = true;
			this.buildOutputText.Size = new System.Drawing.Size(744, 315);
			this.buildOutputText.TabIndex = 0;
			this.buildOutputText.Text = "";
			this.saveOutputToFile.Anchor = ((System.Windows.Forms.AnchorStyles)((System.Windows.Forms.AnchorStyles.Bottom | System.Windows.Forms.AnchorStyles.Left)));
			this.saveOutputToFile.AutoSize = true;
			this.saveOutputToFile.Location = new System.Drawing.Point(12, 334);
			this.saveOutputToFile.Name = "saveOutputToFile";
			this.saveOutputToFile.Size = new System.Drawing.Size(117, 17);
			this.saveOutputToFile.TabIndex = 1;
			this.saveOutputToFile.Text = "Save Output to File";
			this.saveOutputToFile.UseVisualStyleBackColor = true;
			this.linkContextMenu.MenuItems.AddRange(new System.Windows.Forms.MenuItem[] {
			this.openContainingFolder,
			this.openWith});
			this.openContainingFolder.Index = 0;
			this.openContainingFolder.Text = "Open Containing Folder";
			this.openContainingFolder.Click += new System.EventHandler(this.openContainingFolder_Click);
			this.openWith.Index = 1;
			this.openWith.Text = "Open With...";
			this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
			this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
			this.ClientSize = new System.Drawing.Size(768, 363);
			this.Controls.Add(this.saveOutputToFile);
			this.Controls.Add(this.buildOutputText);
			this.Name = "GUIBuildOutput";
			this.Text = "Build Output";
			this.ResumeLayout(false);
			this.PerformLayout();
		}

		#endregion

		private BinaryAssetBuilder.Core.NoScrollRichTextBox buildOutputText;
		private System.Windows.Forms.CheckBox saveOutputToFile;
		private System.Windows.Forms.ContextMenu linkContextMenu;
		private System.Windows.Forms.MenuItem openContainingFolder;
		private System.Windows.Forms.MenuItem openWith;
	}
}

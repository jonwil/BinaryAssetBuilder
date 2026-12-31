using System;
using System.Collections.Generic;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace BinaryAssetBuilder
{
	readonly struct LogLine
	{
		public readonly string Text;

		public readonly Color Color;

		public readonly bool IsBold;

		public LogLine(string text, Color color, bool isBold)
		{
			Text = text;
			Color = color;
			IsBold = isBold;
		}
	}

	// The text of a build log. A block of formatted lines is added in no time, but every single line takes longer the more there are.
	// The control's own links have the same fault, so this class has its own.
	sealed class LogTextBox : RichTextBox
	{
		private struct Link
		{
			public int Start;

			public string Text;
		}

		[StructLayout(LayoutKind.Sequential)]
		private struct ScrollInfo
		{
			public int Size;

			public int Mask;

			public int Minimum;

			public int Maximum;

			public int Page;

			public int Position;

			public int TrackPosition;
		}

		// The window still answers while this many lines are added.
		public const int MaximumLines = 2000;

		private const int WM_SETREDRAW = 0xB;

		private const int WM_SETCURSOR = 0x20;

		private const int EM_CHARFROMPOS = 0xD7;

		private const int EM_GETSCROLLPOS = 0x4DD;

		private const int EM_SETSCROLLPOS = 0x4DE;

		private const int SB_VERT = 1;

		private const int SIF_ALL = 0x17;

		// The name of a file ends before the quote or bracket behind it, but can have such characters itself.
		private static readonly Regex _linkPattern = new Regex(@"(?<=')file://.+?(?='(?!\w))|file://.+?(?=\)(?![\\/\w])| \((?:line|object)|\n|$)", RegexOptions.CultureInvariant);

		private readonly List<Link> _links = new List<Link>();

		// How far it was scrolled when the last line was shown. A lower window hides that line, but nobody has scrolled then.
		private int _endPosition = int.MaxValue;

		// Whether names of files are shown as links, which cause LinkClicked
		private readonly bool _hasLinks;

		public LogTextBox(bool hasLinks)
		{
			_hasLinks = hasLinks;
			ReadOnly = true;
			DetectUrls = false;
			BackColor = SystemColors.Window;
		}

		public void AppendLines(List<LogLine> lines)
		{
			int selectionStart = SelectionStart;
			int selectionLength = SelectionLength;
			Point scrollPosition = GetScrollPosition();
			// What the user looks at or has selected stays where it is.
			bool isAtEnd = selectionLength == 0 && (IsEndVisible() || scrollPosition.Y >= _endPosition);
			SendMessage(Handle, WM_SETREDRAW, IntPtr.Zero, IntPtr.Zero);
			int end = TextLength;
			Select(end, 0);
			SelectedRtf = GetRtf(lines, end);
			if (!isAtEnd)
			{
				Select(selectionStart, selectionLength);
				SendMessage(Handle, EM_SETSCROLLPOS, IntPtr.Zero, ref scrollPosition);
			}
			SendMessage(Handle, WM_SETREDRAW, new IntPtr(1), IntPtr.Zero);
			Invalidate();
			if (isAtEnd)
			{
				ScrollToEnd();
			}
		}

		public void ClearLines()
		{
			Clear();
			_links.Clear();
			_endPosition = int.MaxValue;
		}

		public void ScrollToEnd()
		{
			Select(TextLength, 0);
			ScrollToCaret();
			_endPosition = GetScrollPosition().Y;
		}

		protected override void OnMouseUp(MouseEventArgs e)
		{
			base.OnMouseUp(e);
			string link = e.Button == MouseButtons.Left && SelectionLength == 0 ? GetLink(e.Location) : null;
			if (link != null)
			{
				OnLinkClicked(new LinkClickedEventArgs(link));
			}
		}

		protected override void WndProc(ref Message m)
		{
			if (m.Msg == WM_SETCURSOR && GetLink(PointToClient(MousePosition)) != null)
			{
				Cursor.Current = Cursors.Hand;
				m.Result = new IntPtr(1);
				return;
			}
			base.WndProc(ref m);
		}

		private string GetLink(Point point)
		{
			if (_links.Count == 0 || !ClientRectangle.Contains(point))
			{
				return null;
			}
			// The nearest character, even if the point is not on it
			int position = (int)SendMessage(Handle, EM_CHARFROMPOS, IntPtr.Zero, ref point);
			int first = 0;
			int last = _links.Count - 1;
			while (first < last)
			{
				int middle = (first + last + 1) / 2;
				if (_links[middle].Start <= position)
				{
					first = middle;
				}
				else
				{
					last = middle - 1;
				}
			}
			Link link = _links[first];
			if (position < link.Start || position >= link.Start + link.Text.Length)
			{
				return null;
			}
			Point character = GetPositionFromCharIndex(position);
			return Math.Abs(point.X - character.X) <= Font.Height && point.Y >= character.Y && point.Y <= character.Y + Font.Height ? link.Text : null;
		}

		private Point GetScrollPosition()
		{
			Point position = new Point();
			SendMessage(Handle, EM_GETSCROLLPOS, IntPtr.Zero, ref position);
			return position;
		}

		private bool IsEndVisible()
		{
			ScrollInfo info = new ScrollInfo();
			info.Size = Marshal.SizeOf<ScrollInfo>();
			info.Mask = SIF_ALL;
			return !GetScrollInfo(Handle, SB_VERT, ref info) || info.Page == 0 || info.Position + info.Page + Font.Height >= info.Maximum;
		}

		private string GetRtf(List<LogLine> lines, int position)
		{
			List<Color> colors = new List<Color> { Color.Blue };
			StringBuilder text = new StringBuilder();
			foreach (LogLine line in lines)
			{
				int color = colors.IndexOf(line.Color);
				if (color < 0)
				{
					color = colors.Count;
					colors.Add(line.Color);
				}
				text.Append(line.IsBold ? @"\b" : @"\b0").Append(@"\cf").Append(color + 1).Append(' ');
				int start = 0;
				if (_hasLinks)
				{
					foreach (Match match in _linkPattern.Matches(line.Text))
					{
						AppendRtf(text, line.Text, start, match.Index);
						start = match.Index + match.Length;
						text.Append(@"{\ul\cf1 ");
						AppendRtf(text, line.Text, match.Index, start);
						text.Append('}');
						_links.Add(new Link { Start = position + match.Index, Text = match.Value });
					}
				}
				AppendRtf(text, line.Text, start, line.Text.Length);
				text.Append(@"\par ");
				position += line.Text.Length + 1;
			}
			StringBuilder rtf = new StringBuilder(@"{\rtf1\ansi\uc1{\fonttbl{\f0 ").Append(Font.Name).Append(@";}}{\colortbl;");
			foreach (Color color in colors)
			{
				rtf.AppendFormat(@"\red{0}\green{1}\blue{2};", color.R, color.G, color.B);
			}
			return rtf.Append(@"}\f0\fs").Append((int)Math.Round(Font.SizeInPoints * 2, MidpointRounding.AwayFromZero)).Append(' ').Append(text).Append('}').ToString();
		}

		// Each character stays one, as the positions of links and errors are counted.
		private static void AppendRtf(StringBuilder rtf, string text, int start, int end)
		{
			for (int i = start; i < end; i++)
			{
				char character = text[i];
				switch (character)
				{
				case '\\':
				case '{':
				case '}':
					rtf.Append('\\').Append(character);
					break;
				case '\n':
					rtf.Append(@"\par ");
					break;
				case '\t':
					rtf.Append(@"\tab ");
					break;
				default:
					if (character < ' ')
					{
						rtf.Append(' ');
					}
					else if (character < 0x7F)
					{
						rtf.Append(character);
					}
					else
					{
						rtf.Append(@"\u").Append((short)character).Append('?');
					}
					break;
				}
			}
		}

		[DllImport("user32.dll", CharSet = CharSet.Unicode)]
		private static extern IntPtr SendMessage(IntPtr window, int message, IntPtr wParam, IntPtr lParam);

		[DllImport("user32.dll", CharSet = CharSet.Unicode)]
		private static extern IntPtr SendMessage(IntPtr window, int message, IntPtr wParam, ref Point lParam);

		[DllImport("user32.dll")]
		[return: MarshalAs(UnmanagedType.Bool)]
		private static extern bool GetScrollInfo(IntPtr window, int bar, ref ScrollInfo info);
	}
}

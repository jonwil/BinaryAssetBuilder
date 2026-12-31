using System;
using System.IO;

namespace AssetResolver
{
	// Unpacks the compression EA uses for files in .big files.
	static class RefPack
	{
		public static bool IsPacked(byte[] data)
		{
			return data.Length > 5 && (data[0] & 0x3E) == 0x10 && data[1] == 0xFB;
		}

		public static byte[] Unpack(byte[] data)
		{
			try
			{
				return UnpackData(data);
			}
			catch (Exception e) when (e is IndexOutOfRangeException || e is ArgumentException || e is OverflowException)
			{
				throw new InvalidDataException("A packed file is damaged.", e);
			}
		}

		private static byte[] UnpackData(byte[] data)
		{
			// The sizes have three or four bytes, and that of the packed data can come first.
			int sizeLength = (data[0] & 0x80) != 0 ? 4 : 3;
			int position = 2 + ((data[0] & 1) != 0 ? sizeLength : 0);
			int size = 0;
			for (int i = 0; i < sizeLength; i++)
			{
				size = size << 8 | data[position++];
			}
			byte[] output = new byte[size];
			int written = 0;
			while (true)
			{
				int code = data[position++];
				int plain;
				int length = 0;
				int offset = 0;
				if (code < 0x80)
				{
					int second = data[position++];
					plain = code & 3;
					length = (code >> 2 & 7) + 3;
					offset = ((code & 0x60) << 3 | second) + 1;
				}
				else if (code < 0xC0)
				{
					int second = data[position++];
					int third = data[position++];
					plain = second >> 6;
					length = (code & 0x3F) + 4;
					offset = ((second & 0x3F) << 8 | third) + 1;
				}
				else if (code < 0xE0)
				{
					int second = data[position++];
					int third = data[position++];
					int fourth = data[position++];
					plain = code & 3;
					length = ((code & 0x0C) << 6 | fourth) + 5;
					offset = ((code & 0x10) << 12 | second << 8 | third) + 1;
				}
				else if (code < 0xFC)
				{
					plain = ((code & 0x1F) << 2) + 4;
				}
				else
				{
					plain = code & 3;
				}
				Array.Copy(data, position, output, written, plain);
				position += plain;
				written += plain;
				// The copy can overlap what it writes.
				for (int i = 0; i < length; i++, written++)
				{
					output[written] = output[written - offset];
				}
				if (code >= 0xFC)
				{
					break;
				}
			}
			if (written != size)
			{
				throw new InvalidDataException("A packed file is damaged.");
			}
			return output;
		}
	}
}

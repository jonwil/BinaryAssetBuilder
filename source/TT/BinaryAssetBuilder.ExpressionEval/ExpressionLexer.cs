// $ANTLR 2.7.5 (20050128): "Expression.g" -> "ExpressionLexer.cs"$

	using BinaryAssetBuilder.ExpressionEval;
	using BinaryAssetBuilder;

	// Generate header specific to lexer CSharp file
	using System;
	using Stream                          = System.IO.Stream;
	using TextReader                      = System.IO.TextReader;
	using Hashtable                       = System.Collections.Hashtable;
	using Comparer                        = System.Collections.Comparer;
	
	using TokenStreamException            = antlr.TokenStreamException;
	using TokenStreamIOException          = antlr.TokenStreamIOException;
	using TokenStreamRecognitionException = antlr.TokenStreamRecognitionException;
	using CharStreamException             = antlr.CharStreamException;
	using CharStreamIOException           = antlr.CharStreamIOException;
	using ANTLRException                  = antlr.ANTLRException;
	using CharScanner                     = antlr.CharScanner;
	using InputBuffer                     = antlr.InputBuffer;
	using ByteBuffer                      = antlr.ByteBuffer;
	using CharBuffer                      = antlr.CharBuffer;
	using Token                           = antlr.Token;
	using IToken                          = antlr.IToken;
	using CommonToken                     = antlr.CommonToken;
	using SemanticException               = antlr.SemanticException;
	using RecognitionException            = antlr.RecognitionException;
	using NoViableAltForCharException     = antlr.NoViableAltForCharException;
	using MismatchedCharException         = antlr.MismatchedCharException;
	using TokenStream                     = antlr.TokenStream;
	using LexerSharedInputState           = antlr.LexerSharedInputState;
	using BitSet                          = antlr.collections.impl.BitSet;
	
	public 	class ExpressionLexer : antlr.CharScanner	, TokenStream
	 {
		public const int EOF = 1;
		public const int NULL_TREE_LOOKAHEAD = 3;
		public const int EQ = 4;
		public const int OR = 5;
		public const int AND = 6;
		public const int NE = 7;
		public const int LS = 8;
		public const int GT = 9;
		public const int LE = 10;
		public const int GE = 11;
		public const int PLUS = 12;
		public const int MINUS = 13;
		public const int MUL = 14;
		public const int DIV = 15;
		public const int MOD = 16;
		public const int LPAREN = 17;
		public const int RPAREN = 18;
		public const int INT = 19;
		public const int FLOAT = 20;
		public const int STRING = 21;
		public const int STRING2 = 22;
		public const int DEFINE = 23;
		public const int ROUND = 24;
		public const int WS = 25;
		public const int DIGIT = 26;
		public const int LETTER = 27;
		public const int NUMBER = 28;
		
		
		public ExpressionLexer(Stream ins) : this(new ByteBuffer(ins))
		{
		}
		
		public ExpressionLexer(TextReader r) : this(new CharBuffer(r))
		{
		}
		
		public ExpressionLexer(InputBuffer ib)		 : this(new LexerSharedInputState(ib))
		{
		}
		
		public ExpressionLexer(LexerSharedInputState state) : base(state)
		{
			initialize();
		}
		private void initialize()
		{
			caseSensitiveLiterals = true;
			setCaseSensitive(true);
			literals = new Hashtable(100, (float) 0.4, null, Comparer.Default);
		}
		
		override public IToken nextToken()			//throws TokenStreamException
		{
			IToken theRetToken = null;
tryAgain:
			for (;;)
			{
				IToken _token = null;
				int _ttype = Token.INVALID_TYPE;
				resetText();
				try     // for char stream error handling
				{
					try     // for lexical error handling
					{
						switch ( cached_LA1 )
						{
						case '\t':  case '\n':  case '\r':  case ' ':
						{
							mWS(true);
							theRetToken = returnToken_;
							break;
						}
						case '(':
						{
							mLPAREN(true);
							theRetToken = returnToken_;
							break;
						}
						case ')':
						{
							mRPAREN(true);
							theRetToken = returnToken_;
							break;
						}
						case 'o':
						{
							mOR(true);
							theRetToken = returnToken_;
							break;
						}
						case 'a':
						{
							mAND(true);
							theRetToken = returnToken_;
							break;
						}
						case '=':
						{
							mEQ(true);
							theRetToken = returnToken_;
							break;
						}
						case '!':
						{
							mNE(true);
							theRetToken = returnToken_;
							break;
						}
						case '+':
						{
							mPLUS(true);
							theRetToken = returnToken_;
							break;
						}
						case '-':
						{
							mMINUS(true);
							theRetToken = returnToken_;
							break;
						}
						case '*':
						{
							mMUL(true);
							theRetToken = returnToken_;
							break;
						}
						case '/':
						{
							mDIV(true);
							theRetToken = returnToken_;
							break;
						}
						case '%':
						{
							mMOD(true);
							theRetToken = returnToken_;
							break;
						}
						case 'r':
						{
							mROUND(true);
							theRetToken = returnToken_;
							break;
						}
						case '.':  case '0':  case '1':  case '2':  case '3':  case '4':  case '5':  case '6':  case '7':  case '8':  case '9':
						{
							mNUMBER(true);
							theRetToken = returnToken_;
							break;
						}
						case '"':
						{
							mSTRING(true);
							theRetToken = returnToken_;
							break;
						}
						case '\'':
						{
							mSTRING2(true);
							theRetToken = returnToken_;
							break;
						}
						case '$':
						{
							mDEFINE(true);
							theRetToken = returnToken_;
							break;
						}
						default:
							if ((cached_LA1=='<') && (LA(2)=='='))
							{
								mLE(true);
								theRetToken = returnToken_;
							}
							else if ((cached_LA1=='<') && (true)) {
								mLS(true);
								theRetToken = returnToken_;
							}
							else if ((cached_LA1=='>') && (LA(2)=='=')) {
								mGE(true);
								theRetToken = returnToken_;
							}
							else if ((cached_LA1=='>') && (true)) {
								mGT(true);
								theRetToken = returnToken_;
							}
						else
						{
							if (cached_LA1==EOF_CHAR) { uponEOF(); returnToken_ = makeToken(Token.EOF_TYPE); }
				else {throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());}
						}
						break; }
						if ( null==returnToken_ ) goto tryAgain; // found SKIP token
						_ttype = returnToken_.Type;
						_ttype = testLiteralsTable(_ttype);
						returnToken_.Type = _ttype;
						return returnToken_;
					}
					catch (RecognitionException e) {
							throw new TokenStreamRecognitionException(e);
					}
				}
				catch (CharStreamException cse) {
					if ( cse is CharStreamIOException ) {
						throw new TokenStreamIOException(((CharStreamIOException)cse).io);
					}
					else {
						throw new TokenStreamException(cse.Message);
					}
				}
			}
		}
		
	public void mWS(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = WS;
			
			{
				switch ( cached_LA1 )
				{
				case ' ':
				{
					match(' ');
					break;
				}
				case '\t':
				{
					match('\t');
					break;
				}
				case '\n':
				{
					match('\n');
					break;
				}
				case '\r':
				{
					match('\r');
					break;
				}
				default:
				{
					throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());
				}
				 }
			}
			if (0==inputState.guessing)
			{
				_ttype = Token.SKIP;
			}
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mLPAREN(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = LPAREN;
			
			match('(');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mRPAREN(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = RPAREN;
			
			match(')');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mOR(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = OR;
			
			match("or");
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mAND(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = AND;
			
			match("and");
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mEQ(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = EQ;
			
			match('=');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mNE(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = NE;
			
			match("!=");
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mLE(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = LE;
			
			match("<=");
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mLS(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = LS;
			
			match('<');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mGE(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = GE;
			
			match(">=");
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mGT(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = GT;
			
			match('>');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mPLUS(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = PLUS;
			
			match('+');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mMINUS(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = MINUS;
			
			match('-');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mMUL(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = MUL;
			
			match('*');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mDIV(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = DIV;
			
			match('/');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mMOD(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = MOD;
			
			match('%');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mROUND(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = ROUND;
			
			match("round");
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		protected void mDIGIT(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = DIGIT;
			
			matchRange('0','9');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		protected void mLETTER(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = LETTER;
			
			switch ( cached_LA1 )
			{
			case 'a':  case 'b':  case 'c':  case 'd':  case 'e':  case 'f':  case 'g':  case 'h':  case 'i':  case 'j':  case 'k':  case 'l':  case 'm':  case 'n':  case 'o':  case 'p':  case 'q':  case 'r':  case 's':  case 't':  case 'u':  case 'v':  case 'w':  case 'x':  case 'y':  case 'z':
			{
				matchRange('a','z');
				break;
			}
			case 'A':  case 'B':  case 'C':  case 'D':  case 'E':  case 'F':  case 'G':  case 'H':  case 'I':  case 'J':  case 'K':  case 'L':  case 'M':  case 'N':  case 'O':  case 'P':  case 'Q':  case 'R':  case 'S':  case 'T':  case 'U':  case 'V':  case 'W':  case 'X':  case 'Y':  case 'Z':
			{
				matchRange('A','Z');
				break;
			}
			case '_':
			{
				match('_');
				break;
			}
			default:
			{
				throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());
			}
			 }
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mNUMBER(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = NUMBER;
			
			bool synPredMatched30 = false;
			if (((cached_LA1=='.')))
			{
				int _m30 = mark();
				synPredMatched30 = true;
				inputState.guessing++;
				try {
					{
						match('.');
						mDIGIT(false);
					}
				}
				catch (RecognitionException)
				{
					synPredMatched30 = false;
				}
				rewind(_m30);
				inputState.guessing--;
			}
			if ( synPredMatched30 )
			{
				match('.');
				{ // ( ... )+
				int _cnt32=0;
				for (;;)
				{
					if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
					{
						mDIGIT(false);
					}
					else
					{
						if (_cnt32 >= 1) { goto _loop32_breakloop; } else { throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());; }
					}
					
					_cnt32++;
				}
_loop32_breakloop:			;
				}    // ( ... )+
				if (0==inputState.guessing)
				{
					_ttype = FLOAT;
				}
			}
			else {
			bool synPredMatched36 = false;
				if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
				{
					int _m36 = mark();
					synPredMatched36 = true;
					inputState.guessing++;
					try {
						{
					{ // ( ... )+
							int _cnt35=0;
							for (;;)
							{
								if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
								{
									mDIGIT(false);
								}
								else
								{
									if (_cnt35 >= 1) { goto _loop35_breakloop; } else { throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());; }
								}
								
								_cnt35++;
							}
_loop35_breakloop:			;
							}    // ( ... )+
							match('.');
						}
					}
					catch (RecognitionException)
					{
						synPredMatched36 = false;
					}
					rewind(_m36);
					inputState.guessing--;
				}

				if ( synPredMatched36 )
				{
				{ // ( ... )+
					int _cnt38=0;
					for (;;)
					{
						if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
						{
							mDIGIT(false);
						}
						else
						{
							if (_cnt38 >= 1) { goto _loop38_breakloop; } else { throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());; }
						}
						
						_cnt38++;
					}
_loop38_breakloop:			;
					}    // ( ... )+
					match('.');
					{    // ( ... )*
						for (;;)
						{
							if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
							{
								mDIGIT(false);
							}
							else
							{
								goto _loop40_breakloop;
							}
							
						}
_loop40_breakloop:					;
					}    // ( ... )*
					if (0==inputState.guessing)
					{
						_ttype = FLOAT;
					}
				}
				else {
			bool synPredMatched42 = false;
					if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
					{
						int _m42 = mark();
						synPredMatched42 = true;
						inputState.guessing++;
						try {
							{
									mDIGIT(false);
							}
						}
						catch (RecognitionException)
						{
							synPredMatched42 = false;
						}
						rewind(_m42);
						inputState.guessing--;
					}

					if ( synPredMatched42 )
					{
				{ // ( ... )+
						int _cnt44=0;
						for (;;)
						{
							if (((cached_LA1 >= '0' && cached_LA1 <= '9')))
							{
								mDIGIT(false);
							}
							else
							{
								if (_cnt44 >= 1) { goto _loop44_breakloop; } else { throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());; }
							}
							
							_cnt44++;
						}
_loop44_breakloop:			;
						}    // ( ... )+
						if (0==inputState.guessing)
						{
							_ttype = INT;
						}
					}
					else
					{
						throw new NoViableAltForCharException(cached_LA1, getFilename(), getLine(), getColumn());
					}
					}}
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mSTRING(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = STRING;
			
			match('"');
			{    // ( ... )*
				for (;;)
				{
					if ((tokenSet_0_.member(cached_LA1)))
					{
						{
							match(tokenSet_0_);
						}
					}
					else
					{
						goto _loop48_breakloop;
					}
					
				}
_loop48_breakloop:			;
			}    // ( ... )*
			match('"');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mSTRING2(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = STRING2;
			
			match('\'');
			{    // ( ... )*
				for (;;)
				{
					if ((tokenSet_1_.member(cached_LA1)))
					{
						{
							match(tokenSet_1_);
						}
					}
					else
					{
						goto _loop52_breakloop;
					}
					
				}
_loop52_breakloop:			;
			}    // ( ... )*
			match('\'');
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		public void mDEFINE(bool _createToken) //throws RecognitionException, CharStreamException, TokenStreamException
	{
			int _ttype; IToken _token=null; int _begin=text.Length;
			_ttype = DEFINE;
			
			match('$');
			mLETTER(false);
			{    // ( ... )*
				for (;;)
				{
					switch ( cached_LA1 )
					{
					case 'A':  case 'B':  case 'C':  case 'D':  case 'E':  case 'F':  case 'G':  case 'H':  case 'I':  case 'J':  case 'K':  case 'L':  case 'M':  case 'N':  case 'O':  case 'P':  case 'Q':  case 'R':  case 'S':  case 'T':  case 'U':  case 'V':  case 'W':  case 'X':  case 'Y':  case 'Z':  case '_':  case 'a':  case 'b':  case 'c':  case 'd':  case 'e':  case 'f':  case 'g':  case 'h':  case 'i':  case 'j':  case 'k':  case 'l':  case 'm':  case 'n':  case 'o':  case 'p':  case 'q':  case 'r':  case 's':  case 't':  case 'u':  case 'v':  case 'w':  case 'x':  case 'y':  case 'z':
					{
						mLETTER(false);
						break;
					}
					case '0':  case '1':  case '2':  case '3':  case '4':  case '5':  case '6':  case '7':  case '8':  case '9':
					{
						mDIGIT(false);
						break;
					}
					default:
					{
						goto _loop55_breakloop;
					}
					 }
				}
_loop55_breakloop:			;
			}    // ( ... )*
			if (_createToken && (null == _token) && (_ttype != Token.SKIP))
			{
				_token = makeToken(_ttype);
				_token.setText(text.ToString(_begin, text.Length-_begin));
			}
			returnToken_ = _token;
		}
		
		
		private static long[] mk_tokenSet_0_()
		{
			long[] data = { -17179869185L, -1L, 0L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_0_ = new BitSet(mk_tokenSet_0_());
		private static long[] mk_tokenSet_1_()
		{
			long[] data = { -549755813889L, -1L, 0L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_1_ = new BitSet(mk_tokenSet_1_());
		
	}

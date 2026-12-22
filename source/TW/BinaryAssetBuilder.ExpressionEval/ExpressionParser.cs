// $ANTLR 2.7.5 (20050128): "Expression.g" -> "ExpressionParser.cs"$

	using BinaryAssetBuilder.ExpressionEval;
	using BinaryAssetBuilder;

	// Generate the header common to all output files.
	using System;
	
	using TokenBuffer              = antlr.TokenBuffer;
	using TokenStreamException     = antlr.TokenStreamException;
	using TokenStreamIOException   = antlr.TokenStreamIOException;
	using ANTLRException           = antlr.ANTLRException;
	using LLkParser = antlr.LLkParser;
	using Token                    = antlr.Token;
	using IToken                   = antlr.IToken;
	using TokenStream              = antlr.TokenStream;
	using RecognitionException     = antlr.RecognitionException;
	using NoViableAltException     = antlr.NoViableAltException;
	using MismatchedTokenException = antlr.MismatchedTokenException;
	using SemanticException        = antlr.SemanticException;
	using ParserSharedInputState   = antlr.ParserSharedInputState;
	using BitSet                   = antlr.collections.impl.BitSet;
	
	public 	class ExpressionParser : antlr.LLkParser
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
		
		
	private ExpressionEvaluator _Eval;

	public void SetEvaluator(ExpressionEvaluator e)
	{
		_Eval = e;
	}

	public override void reportError(RecognitionException ex)
	{
		throw new BinaryAssetBuilderException(ErrorCode.ExpressionEvaluationError, "Expression error: {0}", ex.Message);
	}
		
		protected void initialize()
		{
			tokenNames = tokenNames_;
		}
		
		
		protected ExpressionParser(TokenBuffer tokenBuf, int k) : base(tokenBuf, k)
		{
			initialize();
		}
		
		public ExpressionParser(TokenBuffer tokenBuf) : this(tokenBuf,1)
		{
		}
		
		protected ExpressionParser(TokenStream lexer, int k) : base(lexer,k)
		{
			initialize();
		}
		
		public ExpressionParser(TokenStream lexer) : this(lexer,1)
		{
		}
		
		public ExpressionParser(ParserSharedInputState state) : base(state,1)
		{
			initialize();
		}
		
		public ExpressionValue  expr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			
			try {      // for error handling
				match(EQ);
				value=orExpr();
				match(Token.EOF_TYPE);
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_0_);
			}
			return value;
		}
		
		public ExpressionValue  orExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			ExpressionValue rhs;
			
			try {      // for error handling
				value=andExpr();
				{    // ( ... )*
					for (;;)
					{
						if ((LA(1)==OR))
						{
							match(OR);
							rhs=andExpr();
							value.LogicalOr(rhs);
						}
						else
						{
							goto _loop5_breakloop;
						}
						
					}
_loop5_breakloop:				;
				}    // ( ... )*
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_1_);
			}
			return value;
		}
		
		public ExpressionValue  andExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			ExpressionValue rhs;
			
			try {      // for error handling
				value=eqExpr();
				{    // ( ... )*
					for (;;)
					{
						if ((LA(1)==AND))
						{
							match(AND);
							rhs=eqExpr();
							value.LogicalAnd(rhs);
						}
						else
						{
							goto _loop8_breakloop;
						}
						
					}
_loop8_breakloop:				;
				}    // ( ... )*
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_2_);
			}
			return value;
		}
		
		public ExpressionValue  eqExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			ExpressionValue rhs;
			
			try {      // for error handling
				value=relExpr();
				{    // ( ... )*
					for (;;)
					{
						switch ( LA(1) )
						{
						case EQ:
						{
							match(EQ);
							rhs=relExpr();
							value.IsEqual(rhs);
							break;
						}
						case NE:
						{
							match(NE);
							rhs=relExpr();
							value.IsEqual(rhs);
							value.Not();
							break;
						}
						default:
						{
							goto _loop11_breakloop;
						}
						 }
					}
_loop11_breakloop:				;
				}    // ( ... )*
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_3_);
			}
			return value;
		}
		
		public ExpressionValue  relExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			ExpressionValue rhs;
			
			try {      // for error handling
				value=addExpr();
				{    // ( ... )*
					for (;;)
					{
						switch ( LA(1) )
						{
						case LS:
						{
							match(LS);
							rhs=addExpr();
							value.IsLessThan(rhs);
							break;
						}
						case GT:
						{
							match(GT);
							rhs=addExpr();
							value.IsGreaterThan(rhs);
							break;
						}
						case LE:
						{
							match(LE);
							rhs=addExpr();
							value.IsGreaterThan(rhs);
							value.Not();
							break;
						}
						case GE:
						{
							match(GE);
							rhs=addExpr();
							value.IsLessThan(rhs);
							value.Not();
							break;
						}
						default:
						{
							goto _loop14_breakloop;
						}
						 }
					}
_loop14_breakloop:				;
				}    // ( ... )*
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_4_);
			}
			return value;
		}
		
		public ExpressionValue  addExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			ExpressionValue rhs;
			
			try {      // for error handling
				value=mulExpr();
				{    // ( ... )*
					for (;;)
					{
						switch ( LA(1) )
						{
						case PLUS:
						{
							match(PLUS);
							rhs=mulExpr();
							value.Add(rhs);
							break;
						}
						case MINUS:
						{
							match(MINUS);
							rhs=mulExpr();
							value.Subtract(rhs);
							break;
						}
						default:
						{
							goto _loop17_breakloop;
						}
						 }
					}
_loop17_breakloop:				;
				}    // ( ... )*
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_5_);
			}
			return value;
		}
		
		public ExpressionValue  mulExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			ExpressionValue rhs;
			
			try {      // for error handling
				value=unaryExpr();
				{    // ( ... )*
					for (;;)
					{
						switch ( LA(1) )
						{
						case MUL:
						{
							match(MUL);
							rhs=unaryExpr();
							value.Multiply(rhs);
							break;
						}
						case DIV:
						{
							match(DIV);
							rhs=unaryExpr();
							value.Divide(rhs);
							break;
						}
						case MOD:
						{
							match(MOD);
							rhs=unaryExpr();
							value.Modulo(rhs);
							break;
						}
						default:
						{
							goto _loop20_breakloop;
						}
						 }
					}
_loop20_breakloop:				;
				}    // ( ... )*
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_6_);
			}
			return value;
		}
		
		public ExpressionValue  unaryExpr() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			
			try {      // for error handling
				switch ( LA(1) )
				{
				case PLUS:
				{
					match(PLUS);
					value=unaryExpr();
					break;
				}
				case MINUS:
				{
					match(MINUS);
					value=unaryExpr();
					value.Negate();
					break;
				}
				case LPAREN:
				case INT:
				case FLOAT:
				case STRING:
				case STRING2:
				case DEFINE:
				case ROUND:
				{
					value=singleValue();
					break;
				}
				default:
				{
					throw new NoViableAltException(LT(1), getFilename());
				}
				 }
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_7_);
			}
			return value;
		}
		
		public ExpressionValue  singleValue() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			IToken  i = null;
			IToken  f = null;
			IToken  s = null;
			IToken  q = null;
			IToken  d = null;
			
			try {      // for error handling
				switch ( LA(1) )
				{
				case LPAREN:
				{
					match(LPAREN);
					value=orExpr();
					match(RPAREN);
					break;
				}
				case INT:
				{
					i = LT(1);
					match(INT);
					value = ExpressionValue.NewInteger(i.getText());
					break;
				}
				case FLOAT:
				{
					f = LT(1);
					match(FLOAT);
					value = ExpressionValue.NewFloat(f.getText());
					break;
				}
				case STRING:
				{
					s = LT(1);
					match(STRING);
					value = ExpressionValue.NewQuotedString(s.getText());
					break;
				}
				case STRING2:
				{
					q = LT(1);
					match(STRING2);
					value = ExpressionValue.NewQuotedString(q.getText());
					break;
				}
				case DEFINE:
				{
					d = LT(1);
					match(DEFINE);
					value = ExpressionValue.NewFromLookup(_Eval.LookupDefine(d.getText()));
					break;
				}
				case ROUND:
				{
					value=regularFunction();
					break;
				}
				default:
				{
					throw new NoViableAltException(LT(1), getFilename());
				}
				 }
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_7_);
			}
			return value;
		}
		
		public ExpressionValue  regularFunction() //throws RecognitionException, TokenStreamException
	{
			ExpressionValue value = null;
			
			
			try {      // for error handling
				match(ROUND);
				match(LPAREN);
				value=orExpr();
				match(RPAREN);
				value.FuncRound();
			}
			catch (RecognitionException ex)
			{
				reportError(ex);
				recover(ex,tokenSet_7_);
			}
			return value;
		}
		
	private void initializeFactory()
		{
		}
		
		public static readonly string[] tokenNames_ = new string[] {
			@"""<0>""",
			@"""EOF""",
			@"""<2>""",
			@"""NULL_TREE_LOOKAHEAD""",
			@"""EQ""",
			@"""OR""",
			@"""AND""",
			@"""NE""",
			@"""LS""",
			@"""GT""",
			@"""LE""",
			@"""GE""",
			@"""PLUS""",
			@"""MINUS""",
			@"""MUL""",
			@"""DIV""",
			@"""MOD""",
			@"""LPAREN""",
			@"""RPAREN""",
			@"""INT""",
			@"""FLOAT""",
			@"""STRING""",
			@"""STRING2""",
			@"""DEFINE""",
			@"""ROUND""",
			@"""WS""",
			@"""DIGIT""",
			@"""LETTER""",
			@"""NUMBER"""
		};
		
		private static long[] mk_tokenSet_0_()
		{
			long[] data = { 2L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_0_ = new BitSet(mk_tokenSet_0_());
		private static long[] mk_tokenSet_1_()
		{
			long[] data = { 262146L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_1_ = new BitSet(mk_tokenSet_1_());
		private static long[] mk_tokenSet_2_()
		{
			long[] data = { 262178L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_2_ = new BitSet(mk_tokenSet_2_());
		private static long[] mk_tokenSet_3_()
		{
			long[] data = { 262242L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_3_ = new BitSet(mk_tokenSet_3_());
		private static long[] mk_tokenSet_4_()
		{
			long[] data = { 262386L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_4_ = new BitSet(mk_tokenSet_4_());
		private static long[] mk_tokenSet_5_()
		{
			long[] data = { 266226L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_5_ = new BitSet(mk_tokenSet_5_());
		private static long[] mk_tokenSet_6_()
		{
			long[] data = { 278514L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_6_ = new BitSet(mk_tokenSet_6_());
		private static long[] mk_tokenSet_7_()
		{
			long[] data = { 393202L, 0L};
			return data;
		}
		public static readonly BitSet tokenSet_7_ = new BitSet(mk_tokenSet_7_());
		
	}

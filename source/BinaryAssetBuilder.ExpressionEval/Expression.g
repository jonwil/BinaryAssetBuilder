header
{
	using BinaryAssetBuilder.ExpressionEval;
	using BinaryAssetBuilder;
}

options
{
	language = "CSharp";
}

class ExpressionParser extends Parser;

{
	private ExpressionEvaluator _Eval;

	public void SetEvaluator(ExpressionEvaluator e)
	{
		_Eval = e;
	}

	public override void reportError(RecognitionException ex)
	{
		throw new BinaryAssetBuilderException(ErrorCode.ExpressionEvaluationError, "Expression error: {0}", ex.Message);
	}
}

expr returns [ExpressionValue value = null]
	:	EQ value=orExpr EOF
	;

orExpr returns [ExpressionValue value = null]
{
	ExpressionValue rhs;
}
	:	value=andExpr ( OR rhs=andExpr { value.LogicalOr(rhs); } )*
	;

andExpr returns [ExpressionValue value = null]
{
	ExpressionValue rhs;
}
	:	value=eqExpr ( AND rhs=eqExpr { value.LogicalAnd(rhs); } )*
	;

eqExpr returns [ExpressionValue value = null]
{
	ExpressionValue rhs;
}
	:	value=relExpr
		(	EQ rhs=relExpr { value.IsEqual(rhs); }
		|	NE rhs=relExpr { value.IsEqual(rhs); value.Not(); }
		)*
	;

relExpr returns [ExpressionValue value = null]
{
	ExpressionValue rhs;
}
	:	value=addExpr
		(	LS rhs=addExpr { value.IsLessThan(rhs); }
		|	GT rhs=addExpr { value.IsGreaterThan(rhs); }
		|	LE rhs=addExpr { value.IsGreaterThan(rhs); value.Not(); }
		|	GE rhs=addExpr { value.IsLessThan(rhs); value.Not(); }
		)*
	;

addExpr returns [ExpressionValue value = null]
{
	ExpressionValue rhs;
}
	:	value=mulExpr
		(	PLUS rhs=mulExpr { value.Add(rhs); }
		|	MINUS rhs=mulExpr { value.Subtract(rhs); }
		)*
	;

mulExpr returns [ExpressionValue value = null]
{
	ExpressionValue rhs;
}
	:	value=unaryExpr
		(	MUL rhs=unaryExpr { value.Multiply(rhs); }
		|	DIV rhs=unaryExpr { value.Divide(rhs); }
		|	MOD rhs=unaryExpr { value.Modulo(rhs); }
		)*
	;

unaryExpr returns [ExpressionValue value = null]
	:	PLUS value=unaryExpr
	|	MINUS value=unaryExpr { value.Negate(); }
	|	value=singleValue
	;

singleValue returns [ExpressionValue value = null]
	:	LPAREN value=orExpr RPAREN
	|	i:INT { value = ExpressionValue.NewInteger(i.getText()); }
	|	f:FLOAT { value = ExpressionValue.NewFloat(f.getText()); }
	|	s:STRING { value = ExpressionValue.NewQuotedString(s.getText()); }
	|	q:STRING2 { value = ExpressionValue.NewQuotedString(q.getText()); }
	|	d:DEFINE { value = ExpressionValue.NewFromLookup(_Eval.LookupDefine(d.getText())); }
	|	value=regularFunction
	;

regularFunction returns [ExpressionValue value = null]
	:	ROUND LPAREN value=orExpr RPAREN { value.FuncRound(); }
	;

class ExpressionLexer extends Lexer;

options
{
	k = 2;
	charVocabulary = '\0'..'\177';
}

WS
	:	(	' '
		|	'\t'
		|	'\n'
		|	'\r'
		)
		{ $setType(Token.SKIP); }
	;

LPAREN	:	'(' ;
RPAREN	:	')' ;
OR		:	"or" ;
AND		:	"and" ;
EQ		:	'=' ;
NE		:	"!=" ;
LE		:	"<=" ;
LS		:	'<' ;
GE		:	">=" ;
GT		:	'>' ;
PLUS	:	'+' ;
MINUS	:	'-' ;
MUL		:	'*' ;
DIV		:	'/' ;
MOD		:	'%' ;
ROUND	:	"round" ;

protected
DIGIT
	:	'0'..'9'
	;

protected
LETTER
	:	'a'..'z'
	|	'A'..'Z'
	|	'_'
	;

NUMBER
	:	( '.' DIGIT ) => '.' (DIGIT)+ { $setType(FLOAT); }
	|	( (DIGIT)+ '.' ) => (DIGIT)+ '.' (DIGIT)* { $setType(FLOAT); }
	|	( DIGIT ) => (DIGIT)+ { $setType(INT); }
	;

STRING
	:	'"' ( ~'"' )* '"'
	;

STRING2
	:	'\'' ( ~'\'' )* '\''
	;

DEFINE
	:	'$' LETTER ( LETTER | DIGIT )*
	;

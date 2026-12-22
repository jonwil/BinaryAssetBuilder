using System.IO;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder.ExpressionEval
{
	public class ExpressionEvaluator : IExpressionEvaluator
	{
		private AssetDeclarationDocument _Document;

		public ExpressionEvaluator(AssetDeclarationDocument document)
		{
			_Document = document;
		}

		public string LookupDefine(string name)
		{
			name = name.Remove(0, 1);
			Definition definition = null;
			if (_Document.AllDefines.TryGetValue(name, out definition) && definition.EvaluatedValue != null)
			{
				if (definition.Document != _Document)
				{
					_Document.UsedDefines[name] = definition.EvaluatedValue;
				}
				return definition.EvaluatedValue;
			}
			throw new BinaryAssetBuilderException(ErrorCode.ExpressionEvaluationError, "Unknown define {0}", name);
		}

		public string Evaluate(string expression)
		{
			ExpressionLexer lexer = new ExpressionLexer(new StringReader(expression));
			ExpressionParser parser = new ExpressionParser(lexer);
			parser.SetEvaluator(this);
			return parser.expr().AsString();
		}

		public void EvaluateDefinition(Definition definition)
		{
			if (definition.OriginalValue == null)
			{
				return;
			}
			if (definition.OriginalValue.Length > 0 && definition.OriginalValue[0] == '=')
			{
				ExpressionLexer lexer = new ExpressionLexer(new StringReader(definition.OriginalValue));
				ExpressionParser parser = new ExpressionParser(lexer);
				parser.SetEvaluator(this);
				definition.EvaluatedValue = parser.expr().AsString();
			}
			else
			{
				definition.EvaluatedValue = definition.OriginalValue;
			}
			definition.OriginalValue = null;
		}
	}
}

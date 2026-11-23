# B-Minor Grammar

The grammar of B-Minor is written using EBNF notation.

## 1. Program

**Rule 1:**
Program = { Declaration } ;


## 2. Declarations

**Rule 2:**
Declaration =
    GlobalVariableDeclaration
    | FunctionDeclaration 

**Rule 3:**

GlobalVariableDeclaration =
    Identifier ":" VariableType
    [ "=" Initializer ] ";" ;


**Rule 4:**
FunctionDeclaration =
    FunctionHeader ( ";" | "=" Block ) ;


**Rule 5:**
FunctionHeader =
    Identifier ":" "function" ReturnType
    "(" [ ParameterList ] ")" ;


**Rule 6:**
ParameterList =
    Parameter { "," Parameter } ;


**Rule 7:**
Parameter =
    Identifier ":" ParameterType ;


## 3. Types

**Rule 8:**
AtomicType =
    "integer" | "string" | "boolean" | "char" ;


**Rule 9:**
ReturnType =
    AtomicType | "void" ;


**Rule 10:**
VariableType =
    AtomicType | ArrayType ;


**Rule 11:**
ArrayType =
    "array" "[" IntegerLiteral "]" AtomicType ;


**Rule 12:**
ParameterType =
    AtomicType | "array" "[" "]" AtomicType ;


## 4. Initializers

**Rule 13:**
Initializer =
    Expression | ArrayInitializer ;


**Rule 14:**
ArrayInitializer =
    "{" Expression { "," Expression } "}" ;


## 5. Blocks and Statements

**Rule 15:**
Block =
    "{" { BlockItem } "}" ;


**Rule 16:**
BlockItem =
    LocalVariableDeclaration | Statement ;


**Rule 17:**
LocalVariableDeclaration =
    Identifier ":" VariableType
    [ "=" Initializer ] ";" ;


**Rule 18:**
Statement =
    ExpressionStatement
    | ReturnStatement
    | PrintStatement
    | IfStatement
    | ForStatement
    | Block ;


**Rule 19:**
ExpressionStatement =
    Expression ";" ;


**Rule 20:**
ReturnStatement =
    "return" [ Expression ] ";" ;


**Rule 21:**
PrintStatement =
    "print" Expression { "," Expression } ";" ;


**Rule 22:**
IfStatement =
    "if" "(" Expression ")" Statement
    [ "else" Statement ] ;


**Rule 23:**
ForStatement =
    "for" "(" Expression ";" Expression ";" Expression ")"
    Statement ;


## 6. Expressions

**Rule 24:**
Expression =
    AssignmentExpression ;


**Rule 25:**
AssignmentExpression =
    LogicalOrExpression
    [ "=" AssignmentExpression ] ;


**Rule 26:**
LogicalOrExpression =
    LogicalAndExpression
    { "||" LogicalAndExpression } ;


**Rule 27:**
LogicalAndExpression =
    EqualityExpression
    { "&&" EqualityExpression } ;


**Rule 28:**
EqualityExpression =
    RelationalExpression
    { ( "==" | "!=" ) RelationalExpression } ;


**Rule 29:**
RelationalExpression =
    AdditiveExpression
    { ( "<" | "<=" | ">" | ">=" ) AdditiveExpression } ;


**Rule 30:**
AdditiveExpression =
    MultiplicativeExpression
    { ( "+" | "-" ) MultiplicativeExpression } ;


**Rule 31:**
MultiplicativeExpression =
    PowerExpression
    { ( "*" | "/" | "%" ) PowerExpression } ;


**Rule 32:**
PowerExpression =
    UnaryExpression [ "^" PowerExpression ] ;


**Rule 33:**
UnaryExpression =
    ( "!" | "-" ) UnaryExpression
    | PostfixExpression ;


**Rule 34:**

PostfixExpression =
PostfixBase { "++" | "--" } ;

PostfixBase =
PrimaryExpression
{ "[" Expression "]" | "(" [ ArgumentList ] ")" } ;


**Rule 35:**
ArgumentList =
    Expression { "," Expression } ;


**Rule 36:**
PrimaryExpression =
    Identifier
    | IntegerLiteral
    | StringLiteral
    | CharacterLiteral
    | BooleanLiteral
    | "(" Expression ")" ;

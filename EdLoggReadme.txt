I have extended the DDS library to add a callback to SolveBoard.  The callback function
has the format:
	int CallBack(int depth, int hand, int rank, int suit, bool value, bool success, int thread)
If you use NULL (default) for the SolveBoard callback the code works as before.
The thread number is returned so the code can be made thread safe.
The return value is used to control some functions within SoveBoard().
Or these values together to change the SolveBoard processing:
	CALLBACK_NO_TABLE_LOOKUP		// do not use table lookup 
	CALLBACK_NO_EARLY_EXIT			// do not stop when declarer can meet the target 
	CALLBACK_NO_QUICK_TRICKS		// skip quick tricks check 
	CALLBACK_NO_LATER_TRICKS		// skip later tricks check 
	CALLBACK_ALL					// remove all of the above

Using CALLBACK_ALL allows SolveBoard to return lines of play to depth of 0
which means we get the full line of play with a correct score.
This obviously uses more time but allows us to alpha beta pruning to remove
plays which are not optimal for the EW cards. 
The quick cut-off is still present for lines of play where the opponent can 
prevent us from meeting our target or for lines by declarer to meet the target. 
Hence this does not produce all lines of play possible.  This would be too time 
consuming.

There are several different callbacks within the code:
	1. initialize processing (depth < 0)
		callback(-1, 0, 0, 0, false, false, thread);
		DDS saves return value (shown above) to change the processing
	2. a card is played (rank > 0)
		callback(depth, hand, rank, suit, false, false, thread);
		always returns 0
	3. The results of the alpha beta search (rank == 0)
		callback(depth, hand, 0, 0, value, success, thread);
		value == success means this side has met its goal 
		So whenever depth is not decreasing check for depth = 1(mod 4).
		Value == 1 means add a new line of play for NS
		Value == 0 means remove this line of play
		Always returns 0

When using CALLBACK_ALL we can get several hundred thousand lines of play.
However, many of them will achieve a score > target.  If you build a tree of the 
lines of play and use a true alpha beta scoring to prune many branches where the siblings 
have higher scores.  It is still possible of course for some lines of play to have higher 
scores than others. Also it is possible to have poor lines of play because both the 
declarer and the opponents can made poor choices.  These can be pruned out also.  
See the Notes.txt file of the DisplaySolution project for a complete description.



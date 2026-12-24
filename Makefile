CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall
walon: walon.cpp walon_data.inc grammar.hpp grammar_data.inc corpus.hpp corpus_data.inc
	$(CXX) $(CXXFLAGS) -o $@ walon.cpp
walon-static: walon.cpp walon_data.inc grammar.hpp grammar_data.inc corpus.hpp corpus_data.inc
	$(CXX) $(CXXFLAGS) -static -o walon walon.cpp
walon.exe: walon.cpp walon_data.inc grammar.hpp grammar_data.inc corpus.hpp corpus_data.inc
	x86_64-w64-mingw32-g++ $(CXXFLAGS) -static -o $@ walon.cpp
walon_data.inc: lexicon.tsv
	python3 gen_data.py lexicon.tsv walon_data.inc kWalonData
corpus_data.inc: corpus.tsv
	python3 gen_data.py corpus.tsv corpus_data.inc kCorpusData
grammar_data.inc: grammar.tsv
	python3 gen_data.py grammar.tsv grammar_data.inc kGrammarData
clean:
	rm -f walon walon.exe

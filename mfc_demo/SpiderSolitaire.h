#pragma once

#include "framework.h"

enum Suit {
    SPADES = 0
};

enum Rank {
    ACE = 1,
    TWO = 2,
    THREE = 3,
    FOUR = 4,
    FIVE = 5,
    SIX = 6,
    SEVEN = 7,
    EIGHT = 8,
    NINE = 9,
    TEN = 10,
    JACK = 11,
    QUEEN = 12,
    KING = 13
};

struct Card {
    Suit suit;
    Rank rank;
    bool faceUp;

    Card(Suit s = SPADES, Rank r = ACE, bool face = false)
        : suit(s), rank(r), faceUp(face) {}

    bool operator==(const Card& other) const {
        return suit == other.suit && rank == other.rank;
    }

    bool operator!=(const Card& other) const {
        return !(*this == other);
    }
};

class SpiderSolitaireGame {
public:
    static const int NUM_COLUMNS = 10;
    static const int NUM_DECKS = 8;
    static const int CARDS_PER_DECK = 13;
    static const int TOTAL_CARDS = NUM_DECKS * CARDS_PER_DECK;
    static const int FOUNDATION_SIZE = 8;

    static const int CARD_WIDTH = 71;
    static const int CARD_HEIGHT = 96;
    static const int COLUMN_SPACING = 80;
    static const int FACE_DOWN_OFFSET = 15;
    static const int FACE_UP_OFFSET = 30;
    static const int STOCK_PILE_X = 700;
    static const int STOCK_PILE_Y = 500;
    static const int FOUNDATION_X = 700;
    static const int FOUNDATION_Y = 20;
    static const int FOUNDATION_SPACING = 85;

private:
    std::vector<std::vector<Card>> columns;
    std::vector<Card> stockPile;
    std::vector<std::vector<Card>> foundation;

    int selectedColumn;
    int selectedCardIndex;
    bool isDragging;
    POINT dragOffset;
    std::vector<Card> draggedCards;

    COLORREF backgroundColor;
    bool gameStarted;
    int moves;

public:
    SpiderSolitaireGame();
    ~SpiderSolitaireGame();

    void InitializeGame();
    void ShuffleDeck();
    void DealInitialCards();
    void DealStockCards();

    bool CanMoveToColumn(const std::vector<Card>& cards, int targetColumn);
    bool CanMoveCards(int fromColumn, int startCardIndex);
    void MoveCards(int fromColumn, int startCardIndex, int toColumn);
    bool TryAutoMoveToFoundation(int column);
    bool IsSequenceComplete(const std::vector<Card>& sequence);
    void FlipTopCard(int column);

    void OnLButtonDown(HWND hWnd, int x, int y);
    void OnLButtonUp(HWND hWnd, int x, int y);
    void OnMouseMove(HWND hWnd, int x, int y);
    bool OnStockClick(HWND hWnd, int x, int y);

    void Draw(HDC hdc, HWND hWnd);
    void DrawCard(HDC hdc, const Card& card, int x, int y);
    void DrawCardBack(HDC hdc, int x, int y);
    void DrawStockPile(HDC hdc);
    void DrawFoundation(HDC hdc);
    void DrawDraggedCards(HDC hdc, int x, int y);

    bool IsGameWon();
    bool HasValidMoves();
    bool CanDealMore();

    int GetMoves() const { return moves; }
    bool IsGameStarted() const { return gameStarted; }
    void SetBackgroundColor(COLORREF color) { backgroundColor = color; }
    COLORREF GetBackgroundColor() const { return backgroundColor; }

    RECT GetCardRect(int column, int cardIndex);
    int GetColumnAtPosition(int x, int y);
    int GetCardIndexAtPosition(int column, int y);
    bool IsInStockPile(int x, int y);

private:
    void CreateInitialDeck();
    bool IsValidMove(const Card& bottomCard, const Card& topCard);
    int CountFaceUpCards(int column);
};

#include "framework.h"
#include "SpiderSolitaire.h"

SpiderSolitaireGame::SpiderSolitaireGame()
    : selectedColumn(-1), selectedCardIndex(-1), isDragging(false),
      backgroundColor(RGB(0, 128, 64)), gameStarted(false), moves(0),
      suitCount(SUIT_1) {
    columns.resize(NUM_COLUMNS);
    foundation.resize(FOUNDATION_SIZE);
}

SpiderSolitaireGame::~SpiderSolitaireGame() {
}

void SpiderSolitaireGame::CreateInitialDeck() {
    stockPile.clear();
    
    int decksPerSuit = 0;
    std::vector<Suit> usedSuits;
    
    switch (suitCount) {
    case SUIT_1:
        decksPerSuit = 8;
        usedSuits.push_back(SPADES);
        break;
    case SUIT_2:
        decksPerSuit = 4;
        usedSuits.push_back(SPADES);
        usedSuits.push_back(HEARTS);
        break;
    case SUIT_4:
        decksPerSuit = 2;
        usedSuits.push_back(SPADES);
        usedSuits.push_back(HEARTS);
        usedSuits.push_back(DIAMONDS);
        usedSuits.push_back(CLUBS);
        break;
    }
    
    for (size_t s = 0; s < usedSuits.size(); s++) {
        for (int deck = 0; deck < decksPerSuit; deck++) {
            for (int rank = ACE; rank <= KING; rank++) {
                stockPile.emplace_back(usedSuits[s], static_cast<Rank>(rank), false);
            }
        }
    }
}

void SpiderSolitaireGame::ShuffleDeck() {
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(stockPile.begin(), stockPile.end(), g);
}

void SpiderSolitaireGame::InitializeGame() {
    for (auto& col : columns) {
        col.clear();
    }
    for (auto& found : foundation) {
        found.clear();
    }
    stockPile.clear();
    selectedColumn = -1;
    selectedCardIndex = -1;
    isDragging = false;
    moves = 0;
    gameStarted = false;

    CreateInitialDeck();
    ShuffleDeck();
    DealInitialCards();
    gameStarted = true;
}

void SpiderSolitaireGame::DealInitialCards() {
    for (int col = 0; col < NUM_COLUMNS; col++) {
        int cardsToDeal = (col < 4) ? 6 : 5;
        for (int i = 0; i < cardsToDeal; i++) {
            if (!stockPile.empty()) {
                Card card = stockPile.back();
                stockPile.pop_back();
                card.faceUp = (i == cardsToDeal - 1);
                columns[col].push_back(card);
            }
        }
    }
}

void SpiderSolitaireGame::DealStockCards() {
    if (stockPile.empty()) return;

    for (int col = 0; col < NUM_COLUMNS; col++) {
        if (!stockPile.empty()) {
            Card card = stockPile.back();
            stockPile.pop_back();
            card.faceUp = true;
            columns[col].push_back(card);
        }
    }
    moves++;
}

bool SpiderSolitaireGame::IsValidMove(const Card& bottomCard, const Card& topCard) {
    return (topCard.rank == bottomCard.rank - 1);
}

bool SpiderSolitaireGame::IsValidSequenceMove(const Card& bottomCard, const Card& topCard) {
    return (topCard.rank == bottomCard.rank - 1) && (topCard.suit == bottomCard.suit);
}

bool SpiderSolitaireGame::IsSameSuitSequence(const std::vector<Card>& sequence) {
    if (sequence.empty()) return false;
    
    Suit suit = sequence[0].suit;
    for (size_t i = 1; i < sequence.size(); i++) {
        if (sequence[i].suit != suit) return false;
        if (sequence[i].rank != sequence[i-1].rank - 1) return false;
    }
    return true;
}

bool SpiderSolitaireGame::CanMoveToColumn(const std::vector<Card>& cards, int targetColumn) {
    if (cards.empty()) return false;

    const Card& movingBottom = cards.front();

    if (columns[targetColumn].empty()) {
        return true;
    }

    const Card& targetTop = columns[targetColumn].back();
    return IsValidMove(targetTop, movingBottom);
}

bool SpiderSolitaireGame::CanMoveCards(int fromColumn, int startCardIndex) {
    if (fromColumn < 0 || fromColumn >= NUM_COLUMNS) return false;
    if (startCardIndex < 0 || startCardIndex >= (int)columns[fromColumn].size()) return false;

    const auto& col = columns[fromColumn];
    
    if (!col[startCardIndex].faceUp) return false;

    if ((int)col.size() == startCardIndex + 1) {
        return true;
    }

    for (int i = startCardIndex + 1; i < (int)col.size(); i++) {
        if (!col[i].faceUp) return false;
        if (!IsValidSequenceMove(col[i-1], col[i])) return false;
    }

    return true;
}

void SpiderSolitaireGame::MoveCards(int fromColumn, int startCardIndex, int toColumn) {
    if (fromColumn == toColumn) return;
    if (!CanMoveCards(fromColumn, startCardIndex)) return;

    std::vector<Card> cardsToMove;
    for (int i = startCardIndex; i < (int)columns[fromColumn].size(); i++) {
        cardsToMove.push_back(columns[fromColumn][i]);
    }

    if (!CanMoveToColumn(cardsToMove, toColumn)) return;

    for (int i = startCardIndex; i < (int)columns[fromColumn].size(); i++) {
        columns[toColumn].push_back(columns[fromColumn][i]);
    }

    columns[fromColumn].erase(columns[fromColumn].begin() + startCardIndex, columns[fromColumn].end());

    FlipTopCard(fromColumn);
    moves++;

    for (int col = 0; col < NUM_COLUMNS; col++) {
        TryAutoMoveToFoundation(col);
    }
}

bool SpiderSolitaireGame::IsSequenceComplete(const std::vector<Card>& sequence) {
    if (sequence.size() != 13) return false;

    if (sequence[0].rank != KING) return false;
    if (sequence[12].rank != ACE) return false;

    Suit suit = sequence[0].suit;
    for (int i = 0; i < 12; i++) {
        if (sequence[i].rank != sequence[i+1].rank + 1) return false;
        if (sequence[i].suit != suit) return false;
    }

    return true;
}

bool SpiderSolitaireGame::TryAutoMoveToFoundation(int column) {
    if (column < 0 || column >= NUM_COLUMNS) return false;

    const auto& col = columns[column];
    if (col.size() < 13) return false;

    int startIdx = (int)col.size() - 13;
    std::vector<Card> sequence(col.begin() + startIdx, col.end());

    if (!IsSequenceComplete(sequence)) return false;

    for (int i = 0; i < FOUNDATION_SIZE; i++) {
        if (foundation[i].empty()) {
            foundation[i] = sequence;
            columns[column].erase(columns[column].begin() + startIdx, columns[column].end());
            FlipTopCard(column);
            return true;
        }
    }

    return false;
}

void SpiderSolitaireGame::FlipTopCard(int column) {
    if (column < 0 || column >= NUM_COLUMNS) return;
    if (columns[column].empty()) return;

    Card& topCard = columns[column].back();
    if (!topCard.faceUp) {
        topCard.faceUp = true;
    }
}

int SpiderSolitaireGame::CountFaceUpCards(int column) {
    if (column < 0 || column >= NUM_COLUMNS) return 0;

    int count = 0;
    for (auto it = columns[column].rbegin(); it != columns[column].rend(); ++it) {
        if (it->faceUp) count++;
        else break;
    }
    return count;
}

RECT SpiderSolitaireGame::GetCardRect(int column, int cardIndex) {
    RECT rect;
    int x = 20 + column * COLUMN_SPACING;
    int y = 20;

    for (int i = 0; i < cardIndex; i++) {
        if (columns[column][i].faceUp) {
            y += FACE_UP_OFFSET;
        } else {
            y += FACE_DOWN_OFFSET;
        }
    }

    rect.left = x;
    rect.top = y;
    rect.right = x + CARD_WIDTH;
    rect.bottom = y + CARD_HEIGHT;

    return rect;
}

int SpiderSolitaireGame::GetColumnAtPosition(int x, int y) {
    for (int col = 0; col < NUM_COLUMNS; col++) {
        int colX = 20 + col * COLUMN_SPACING;
        if (x >= colX && x < colX + CARD_WIDTH) {
            return col;
        }
    }
    return -1;
}

int SpiderSolitaireGame::GetCardIndexAtPosition(int column, int y) {
    if (column < 0 || column >= NUM_COLUMNS) return -1;
    if (columns[column].empty()) return -1;

    int currentY = 20;
    for (int i = 0; i < (int)columns[column].size(); i++) {
        int offset = columns[column][i].faceUp ? FACE_UP_OFFSET : FACE_DOWN_OFFSET;
        if (i == (int)columns[column].size() - 1) {
            if (y >= currentY && y < currentY + CARD_HEIGHT) {
                return i;
            }
        } else {
            if (y >= currentY && y < currentY + offset) {
                return i;
            }
        }
        currentY += offset;
    }

    return -1;
}

bool SpiderSolitaireGame::IsInStockPile(int x, int y) {
    return (x >= STOCK_PILE_X && x < STOCK_PILE_X + CARD_WIDTH &&
            y >= STOCK_PILE_Y && y < STOCK_PILE_Y + CARD_HEIGHT);
}

void SpiderSolitaireGame::OnLButtonDown(HWND hWnd, int x, int y) {
    if (!gameStarted) return;

    if (IsInStockPile(x, y)) {
        if (!stockPile.empty()) {
            DealStockCards();
            InvalidateRect(hWnd, NULL, TRUE);
        }
        return;
    }

    int col = GetColumnAtPosition(x, y);
    if (col < 0) return;

    int cardIdx = GetCardIndexAtPosition(col, y);
    if (cardIdx < 0) return;

    if (!columns[col][cardIdx].faceUp) return;

    if (CanMoveCards(col, cardIdx)) {
        selectedColumn = col;
        selectedCardIndex = cardIdx;
        isDragging = true;

        RECT cardRect = GetCardRect(col, cardIdx);
        dragOffset.x = x - cardRect.left;
        dragOffset.y = y - cardRect.top;

        draggedCards.clear();
        for (int i = cardIdx; i < (int)columns[col].size(); i++) {
            draggedCards.push_back(columns[col][i]);
        }

        SetCapture(hWnd);
        SetCursor(LoadCursor(NULL, IDC_HAND));
    }
}

void SpiderSolitaireGame::OnLButtonUp(HWND hWnd, int x, int y) {
    if (!isDragging) return;

    ReleaseCapture();
    SetCursor(LoadCursor(NULL, IDC_ARROW));

    int targetCol = GetColumnAtPosition(x, y);
    
    if (targetCol >= 0 && targetCol != selectedColumn) {
        if (CanMoveToColumn(draggedCards, targetCol)) {
            MoveCards(selectedColumn, selectedCardIndex, targetCol);
        }
    }

    isDragging = false;
    selectedColumn = -1;
    selectedCardIndex = -1;
    draggedCards.clear();

    InvalidateRect(hWnd, NULL, TRUE);

    if (IsGameWon()) {
        MessageBox(hWnd, L"Congratulations! You won!", L"Game Over", MB_OK | MB_ICONINFORMATION);
    }
}

void SpiderSolitaireGame::OnMouseMove(HWND hWnd, int x, int y) {
    if (!isDragging) return;

    InvalidateRect(hWnd, NULL, TRUE);
}

void SpiderSolitaireGame::Draw(HDC hdc, HWND hWnd) {
    RECT rect;
    GetClientRect(hWnd, &rect);

    HBRUSH hBrush = CreateSolidBrush(backgroundColor);
    FillRect(hdc, &rect, hBrush);
    DeleteObject(hBrush);

    if (!gameStarted) {
        RECT textRect;
        textRect.left = 0;
        textRect.top = 0;
        textRect.right = rect.right;
        textRect.bottom = rect.bottom;

        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkMode(hdc, TRANSPARENT);
        HFONT hFont = CreateFont(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
        
        DrawText(hdc, L"Spider Solitaire", -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        
        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);

        textRect.top = rect.bottom / 2 + 50;
        hFont = CreateFont(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                          DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        hOldFont = (HFONT)SelectObject(hdc, hFont);
        DrawText(hdc, L"Click \"Game -> Start Game\" to begin", -1, &textRect, DT_CENTER | DT_TOP | DT_SINGLELINE);
        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);
        return;
    }

    for (int col = 0; col < NUM_COLUMNS; col++) {
        int currentY = 20;
        int x = 20 + col * COLUMN_SPACING;

        if (columns[col].empty()) {
            HPEN hPen = CreatePen(PS_DASH, 1, RGB(255, 255, 255));
            HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, x, 20, x + CARD_WIDTH, 20 + CARD_HEIGHT);
            SelectObject(hdc, hOldBrush);
            SelectObject(hdc, hOldPen);
            DeleteObject(hPen);
            continue;
        }

        for (int i = 0; i < (int)columns[col].size(); i++) {
            if (isDragging && col == selectedColumn && i >= selectedCardIndex) {
                currentY += columns[col][i].faceUp ? FACE_UP_OFFSET : FACE_DOWN_OFFSET;
                continue;
            }

            if (columns[col][i].faceUp) {
                DrawCard(hdc, columns[col][i], x, currentY);
            } else {
                DrawCardBack(hdc, x, currentY);
            }
            currentY += columns[col][i].faceUp ? FACE_UP_OFFSET : FACE_DOWN_OFFSET;
        }
    }

    DrawFoundation(hdc);
    DrawStockPile(hdc);

    if (isDragging && !draggedCards.empty()) {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hWnd, &pt);
        int drawX = pt.x - dragOffset.x;
        int drawY = pt.y - dragOffset.y;
        DrawDraggedCards(hdc, drawX, drawY);
    }

    WCHAR movesText[64];
    swprintf_s(movesText, L"Moves: %d", moves);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, 20, rect.bottom - 30, movesText, (int)wcslen(movesText));

    WCHAR suitText[64];
    switch (suitCount) {
    case SUIT_1:
        wcscpy_s(suitText, L"Suits: 1");
        break;
    case SUIT_2:
        wcscpy_s(suitText, L"Suits: 2");
        break;
    case SUIT_4:
        wcscpy_s(suitText, L"Suits: 4");
        break;
    }
    TextOut(hdc, 120, rect.bottom - 30, suitText, (int)wcslen(suitText));
}

void SpiderSolitaireGame::DrawCard(HDC hdc, const Card& card, int x, int y) {
    HBRUSH hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
    HPEN hBlackPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hWhiteBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBlackPen);
    
    RoundRect(hdc, x, y, x + CARD_WIDTH, y + CARD_HEIGHT, 5, 5);

    COLORREF textColor;
    const WCHAR* suitStr;
    switch (card.suit) {
    case SPADES:
        textColor = RGB(0, 0, 0);
        suitStr = L"\x2660";
        break;
    case HEARTS:
        textColor = RGB(255, 0, 0);
        suitStr = L"\x2665";
        break;
    case DIAMONDS:
        textColor = RGB(255, 0, 0);
        suitStr = L"\x2666";
        break;
    case CLUBS:
        textColor = RGB(0, 0, 0);
        suitStr = L"\x2663";
        break;
    default:
        textColor = RGB(0, 0, 0);
        suitStr = L"\x2660";
        break;
    }

    SetTextColor(hdc, textColor);
    SetBkMode(hdc, TRANSPARENT);

    WCHAR rankChar[8];
    switch (card.rank) {
    case ACE: wcscpy_s(rankChar, L"A"); break;
    case JACK: wcscpy_s(rankChar, L"J"); break;
    case QUEEN: wcscpy_s(rankChar, L"Q"); break;
    case KING: wcscpy_s(rankChar, L"K"); break;
    default: swprintf_s(rankChar, L"%d", card.rank); break;
    }

    HFONT hFont = CreateFont(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    TextOut(hdc, x + 5, y + 3, rankChar, (int)wcslen(rankChar));
    TextOut(hdc, x + 5, y + 18, suitStr, 1);

    SIZE size;
    GetTextExtentPoint32(hdc, rankChar, (int)wcslen(rankChar), &size);
    TextOut(hdc, x + CARD_WIDTH - 5 - size.cx, y + CARD_HEIGHT - 18 - 14, rankChar, (int)wcslen(rankChar));
    TextOut(hdc, x + CARD_WIDTH - 5 - 14, y + CARD_HEIGHT - 18, suitStr, 1);

    HFONT hBigFont = CreateFont(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    SelectObject(hdc, hBigFont);
    TextOut(hdc, x + (CARD_WIDTH - 36) / 2, y + (CARD_HEIGHT - 36) / 2, suitStr, 1);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
    DeleteObject(hBigFont);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hWhiteBrush);
    DeleteObject(hBlackPen);
}

void SpiderSolitaireGame::DrawCardBack(HDC hdc, int x, int y) {
    HBRUSH hBlueBrush = CreateSolidBrush(RGB(0, 0, 139));
    HPEN hBlackPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBlueBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBlackPen);
    
    RoundRect(hdc, x, y, x + CARD_WIDTH, y + CARD_HEIGHT, 5, 5);

    HPEN hPatternPen = CreatePen(PS_SOLID, 1, RGB(0, 100, 200));
    SelectObject(hdc, hPatternPen);
    for (int i = x + 8; i < x + CARD_WIDTH - 8; i += 8) {
        for (int j = y + 8; j < y + CARD_HEIGHT - 8; j += 8) {
            if ((i + j) % 16 == 0) {
                MoveToEx(hdc, i - 3, j - 3, NULL);
                LineTo(hdc, i + 3, j + 3);
                MoveToEx(hdc, i + 3, j - 3, NULL);
                LineTo(hdc, i - 3, j + 3);
            }
        }
    }

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBlueBrush);
    DeleteObject(hBlackPen);
    DeleteObject(hPatternPen);
}

void SpiderSolitaireGame::DrawStockPile(HDC hdc) {
    if (stockPile.empty()) {
        return;
    }

    int stackHeight = min((int)stockPile.size(), 5);
    for (int i = 0; i < stackHeight; i++) {
        DrawCardBack(hdc, STOCK_PILE_X, STOCK_PILE_Y - i * 3);
    }

    WCHAR countText[16];
    swprintf_s(countText, L"%d", (int)stockPile.size());
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    HFONT hFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    TextOut(hdc, STOCK_PILE_X + CARD_WIDTH + 10, STOCK_PILE_Y + CARD_HEIGHT / 2 - 8, 
            countText, (int)wcslen(countText));
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void SpiderSolitaireGame::DrawFoundation(HDC hdc) {
    for (int i = 0; i < FOUNDATION_SIZE; i++) {
        int x = FOUNDATION_X;
        int y = FOUNDATION_Y + i * FOUNDATION_SPACING;

        if (foundation[i].empty()) {
            HPEN hPen = CreatePen(PS_DASH, 1, RGB(255, 255, 255));
            HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, x, y, x + CARD_WIDTH, y + CARD_HEIGHT);
            SelectObject(hdc, hOldBrush);
            SelectObject(hdc, hOldPen);
            DeleteObject(hPen);
        } else {
            DrawCard(hdc, foundation[i].back(), x, y);
        }
    }
}

void SpiderSolitaireGame::DrawDraggedCards(HDC hdc, int x, int y) {
    for (size_t i = 0; i < draggedCards.size(); i++) {
        int cardY = y + (int)i * FACE_UP_OFFSET;
        DrawCard(hdc, draggedCards[i], x, cardY);
    }
}

bool SpiderSolitaireGame::IsGameWon() {
    int completedPiles = 0;
    for (const auto& found : foundation) {
        if (!found.empty()) {
            completedPiles++;
        }
    }
    return completedPiles == FOUNDATION_SIZE;
}

bool SpiderSolitaireGame::HasValidMoves() {
    for (int col = 0; col < NUM_COLUMNS; col++) {
        if (columns[col].empty()) continue;

        int faceUpStart = -1;
        for (int i = (int)columns[col].size() - 1; i >= 0; i--) {
            if (columns[col][i].faceUp) {
                faceUpStart = i;
            } else {
                break;
            }
        }

        if (faceUpStart < 0) continue;

        for (int startIdx = faceUpStart; startIdx < (int)columns[col].size(); startIdx++) {
            std::vector<Card> sequence;
            for (int i = startIdx; i < (int)columns[col].size(); i++) {
                sequence.push_back(columns[col][i]);
            }

            if (startIdx < (int)columns[col].size() - 1) {
                if (!IsSameSuitSequence(sequence)) {
                    continue;
                }
            }

            for (int targetCol = 0; targetCol < NUM_COLUMNS; targetCol++) {
                if (targetCol == col) continue;
                if (CanMoveToColumn(sequence, targetCol)) {
                    return true;
                }
            }
        }
    }

    return false;
}

bool SpiderSolitaireGame::CanDealMore() {
    return !stockPile.empty();
}

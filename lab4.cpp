#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <memory>
#include <stdexcept>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

const std::string SUIT_SYMBOLS[] = {
    "H",   // Hearts
    "D",   // Diamonds
    "C",   // Clubs
    "S"    // Spades
};

enum class Rank {
    Ace = 1, Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten,
    Jack, Queen, King
};

enum class Suit {
    Hearts, Diamonds, Clubs, Spades
};

class Card {
private:
    Rank rank_;
    Suit suit_;
public:
    Card(Rank rank, Suit suit) : rank_(rank), suit_(suit) {}

    int getBaseValue() const {
        switch (rank_) {
        case Rank::Ace:   return 11;
        case Rank::Jack:  return 10;
        case Rank::Queen: return 10;
        case Rank::King:  return 10;
        default: return static_cast<int>(rank_);
        }
    }

    Rank getRank() const { return rank_; }
    Suit getSuit() const { return suit_; }

    friend std::ostream& operator<<(std::ostream& os, const Card& card);
};

std::ostream& operator<<(std::ostream& os, const Card& card) {
    switch (card.rank_) {
    case Rank::Ace:   os << 'A'; break;
    case Rank::Jack:  os << 'J'; break;
    case Rank::Queen: os << 'Q'; break;
    case Rank::King:  os << 'K'; break;
    default: os << static_cast<int>(card.rank_);
    }
    int idx = static_cast<int>(card.suit_);
    os << SUIT_SYMBOLS[idx];
    return os;
}

class Deck {
public:
    std::vector<Card> cards_;
public:
    Deck() {
        for (int s = 0; s < 4; ++s) {
            Suit suit = static_cast<Suit>(s);
            for (int r = 1; r <= 13; ++r) {
                Rank rank = static_cast<Rank>(r);
                cards_.emplace_back(rank, suit);
            }
        }
    }

    void shuffle(std::mt19937& rng) {
        std::shuffle(cards_.begin(), cards_.end(), rng);
    }

    Card drawCard() {
        if (cards_.empty()) throw std::runtime_error("Колода пуста");
        Card card = cards_.back();
        cards_.pop_back();
        return card;
    }

    size_t size() const { return cards_.size(); }

    const std::vector<Card>& getCards() const { return cards_; }
};

class MultiDeck {
private:
    std::vector<Card> cards_;
public:
    MultiDeck(int numDecks) {
        for (int i = 0; i < numDecks; ++i) {
            Deck d;
            for (const Card& c : d.getCards()) {
                cards_.push_back(c);
            }
        }
    }

    void shuffle(std::mt19937& rng) {
        std::shuffle(cards_.begin(), cards_.end(), rng);
    }

    Card drawCard() {
        if (cards_.empty()) throw std::runtime_error("Башмак пуст");
        Card card = cards_.back();
        cards_.pop_back();
        return card;
    }

    size_t size() const { return cards_.size(); }

    const std::vector<Card>& getCards() const { return cards_; }
};

class BustException : public std::exception {
public:
    const char* what() const noexcept override {
        return "Перебор!";
    }
};

int bestScore(const std::vector<Card>& hand) {
    int sum = 0;
    int aces = 0;
    for (const Card& card : hand) {
        int val = card.getBaseValue();
        if (card.getRank() == Rank::Ace) {
            aces++;
            sum += 11;
        }
        else {
            sum += val;
        }
    }
    while (sum > 21 && aces > 0) {
        sum -= 10;
        aces--;
    }
    return sum;
}

class Hand {
public:
    std::vector<Card> cards;
    int bet;

    Hand(int initialBet) : bet(initialBet) {}

    void addCard(const Card& card) {
        cards.push_back(card);
    }

    int getScore() const {
        return bestScore(cards);
    }

    bool isBusted() const {
        return getScore() > 21;
    }

    bool isBlackjack() const {
        return cards.size() == 2 && getScore() == 21;
    }

    void clear() {
        cards.clear();
    }
};

class Player {
protected:
    std::string name_;
    int balance_;
    std::vector<Hand> hands_;
public:
    Player(const std::string& name, int startingBalance)
        : name_(name), balance_(startingBalance) {}

    virtual ~Player() = default;

    const std::string& getName() const { return name_; }
    int getBalance() const { return balance_; }
    void addBalance(int amount) { balance_ += amount; }
    bool canBet(int amount) const { return balance_ >= amount; }

    void placeBet(int amount) {
        if (!canBet(amount)) throw std::runtime_error("Недостаточно средств");
        balance_ -= amount;
        hands_.clear();
        hands_.emplace_back(amount);
    }

    void addCardToHand(size_t handIdx, const Card& card) {
        if (handIdx >= hands_.size()) throw std::out_of_range("Неверный индекс руки");
        hands_[handIdx].addCard(card);
    }

    Hand& getHand(size_t idx) { return hands_[idx]; }
    const Hand& getHand(size_t idx) const { return hands_[idx]; }
    size_t handCount() const { return hands_.size(); }

    void clearHands() {
        hands_.clear();
    }

    bool splitHand(size_t handIdx) {
        if (handIdx >= hands_.size()) return false;
        Hand& hand = hands_[handIdx];
        if (hand.cards.size() != 2) return false;
        if (hand.cards[0].getRank() != hand.cards[1].getRank()) return false;
        if (balance_ < hand.bet) return false;

        Card secondCard = hand.cards[1];
        hand.cards.pop_back();

        balance_ -= hand.bet;
        hands_.emplace_back(hand.bet);
        hands_.back().addCard(secondCard);

        return true;
    }
};

class Dealer : public Player {
public:
    Dealer() : Player("Дилер", 0) {}

    std::string showFirstCard() const {
        if (hands_.empty() || hands_[0].cards.empty())
            return "??";
        std::ostringstream oss;
        oss << hands_[0].cards[0];
        return oss.str();
    }

    void playTurn(MultiDeck& deck, std::mt19937& rng) {
        if (hands_.empty()) return;
        Hand& hand = hands_[0];
        while (hand.getScore() < 17) {
            Card c = deck.drawCard();
            hand.addCard(c);
        }
    }

    void resetHand() {
        hands_.clear();
        hands_.emplace_back(0);
    }

    void giveInitialCards(MultiDeck& deck, std::mt19937& rng) {
        resetHand();
        hands_[0].addCard(deck.drawCard());
        hands_[0].addCard(deck.drawCard());
    }
};

class IFormattable {
public:
    virtual std::string format() const = 0;
    virtual ~IFormattable() = default;
};

void prettyPrint(const IFormattable& obj) {
    std::cout << "Форматированный объект:\n" << obj.format() << std::endl;
}

class ClassAdapterMultiDeck : public MultiDeck, public IFormattable {
public:
    ClassAdapterMultiDeck(int numDecks) : MultiDeck(numDecks) {}
    std::string format() const override {
        std::ostringstream oss;
        oss << "ClassAdapter: Башмак содержит " << size() << " карт.\n";
        oss << "Первые 5 карт: ";
        const auto& cards = getCards();
        int count = 0;
        for (const auto& c : cards) {
            if (count++ >= 5) break;
            oss << c << " ";
        }
        return oss.str();
    }
};

class ObjectAdapterMultiDeck : public IFormattable {
private:
    const MultiDeck& deck_;
public:
    ObjectAdapterMultiDeck(const MultiDeck& deck) : deck_(deck) {}
    std::string format() const override {
        std::ostringstream oss;
        oss << "ObjectAdapter: В башмаке " << deck_.size() << " карт.\n";
        oss << "Всего карт: " << deck_.size();
        return oss.str();
    }
};

class Game {
private:
    std::unique_ptr<Player> player;
    std::unique_ptr<Dealer> dealer;
    MultiDeck shoe;
    std::mt19937 rng;

public:
    Game(int startingBalance, int numDecks = 4)
        : shoe(numDecks), rng(std::random_device{}())
    {
        player = std::make_unique<Player>("Игрок", startingBalance);
        dealer = std::make_unique<Dealer>();
    }

    void playRound() {
        if (player->getBalance() <= 0) {
            std::cout << "У вас закончились деньги. Игра окончена.\n";
            return;
        }

        int bet = 0;
        std::cout << "\nВаш баланс: " << player->getBalance() << "\nВаша ставка? ";
        std::cin >> bet;
        if (!player->canBet(bet)) {
            std::cout << "Недостаточно средств. Попробуйте снова.\n";
            return;
        }
        player->placeBet(bet);

        shoe.shuffle(rng);

        dealer->giveInitialCards(shoe, rng);
        player->addCardToHand(0, shoe.drawCard());
        player->addCardToHand(0, shoe.drawCard());

        printGameState(false);

        bool splitted = false;
        if (player->getHand(0).cards.size() == 2 &&
            player->getHand(0).cards[0].getRank() == player->getHand(0).cards[1].getRank() &&
            player->getBalance() >= player->getHand(0).bet) {
            std::cout << "Хотите сплит? (1 - да, 0 - нет): ";
            int choice;
            std::cin >> choice;
            if (choice == 1) {
                if (player->splitHand(0)) {
                    splitted = true;
                    for (size_t i = 0; i < player->handCount(); ++i) {
                        player->addCardToHand(i, shoe.drawCard());
                    }
                    std::cout << "Сплит выполнен! Теперь у вас две руки.\n";
                    printGameState(false);
                }
                else {
                    std::cout << "Сплит невозможен (не хватает денег или не пара).\n";
                }
            }
        }

        for (size_t handIdx = 0; handIdx < player->handCount(); ++handIdx) {
            Hand& hand = player->getHand(handIdx);
            if (hand.isBlackjack()) {
                std::cout << "\n--- Рука " << handIdx + 1 << " ---\n";
                std::cout << "BLACKJACK! ";
                continue;
            }
            bool finished = false;
            while (!finished && !hand.isBusted()) {
                std::cout << "\n--- Рука " << handIdx + 1 << " ---\n";
                std::cout << "Ваши карты: ";
                for (const Card& c : hand.cards) std::cout << c << " ";
                std::cout << " (очки: " << hand.getScore() << ")\n";
                std::cout << "1. Хватит\n2. Ещё карту\n";
                int choice;
                std::cin >> choice;
                if (choice == 2) {
                    try {
                        Card newCard = shoe.drawCard();
                        hand.addCard(newCard);
                        std::cout << "Вы взяли " << newCard << "\n";
                        if (hand.isBusted()) {
                            throw BustException();
                        }
                    }
                    catch (const BustException& e) {
                        std::cout << e.what() << " Вы проиграли на этой руке!\n";
                        finished = true;
                    }
                }
                else {
                    finished = true;
                }
            }
        }

        bool anyHandAlive = false;
        for (size_t i = 0; i < player->handCount(); ++i) {
            if (!player->getHand(i).isBusted()) anyHandAlive = true;
        }
        if (anyHandAlive) {
            dealer->playTurn(shoe, rng);
        }
        printGameState(true);

        for (size_t i = 0; i < player->handCount(); ++i) {
            Hand& hand = player->getHand(i);
            int playerScore = hand.getScore();
            int dealerScore = dealer->getHand(0).getScore();
            int betAmount = hand.bet;

            if (hand.isBusted()) {
                std::cout << "Рука " << i + 1 << " перебор. Ставка потеряна.\n";
                continue;
            }
            if (hand.isBlackjack() && dealer->getHand(0).cards.size() == 2 &&
                dealer->getHand(0).isBlackjack()) {
                std::cout << "Рука " << i + 1 << ": Ничья (Blackjack у обоих). Ставка возвращена.\n";
                player->addBalance(betAmount);
            }
            else if (hand.isBlackjack()) {
                int win = static_cast<int>(betAmount * 1.5);
                std::cout << "Рука " << i + 1 << ": BLACKJACK! Выигрыш: " << win << "\n";
                player->addBalance(betAmount + win);
            }
            else if (dealer->getHand(0).isBusted()) {
                std::cout << "Рука " << i + 1 << ": Дилер перебрал. Вы выиграли " << betAmount << "\n";
                player->addBalance(betAmount * 2);
            }
            else if (playerScore > dealerScore) {
                std::cout << "Рука " << i + 1 << ": Вы выиграли! +" << betAmount << "\n";
                player->addBalance(betAmount * 2);
            }
            else if (playerScore < dealerScore) {
                std::cout << "Рука " << i + 1 << ": Вы проиграли. Ставка потеряна.\n";
            }
            else {
                std::cout << "Рука " << i + 1 << ": Ничья. Ставка возвращена.\n";
                player->addBalance(betAmount);
            }
        }

        player->clearHands();
        dealer->resetHand();
    }

private:
    void printGameState(bool revealDealer) const {
        std::cout << "\n=== СОСТОЯНИЕ ИГРЫ ===\n";
        std::cout << "Карт в башмаке: " << shoe.size() << "\n";
        std::cout << "Дилер: ";
        if (dealer->handCount() > 0) {
            const Hand& dh = dealer->getHand(0);
            if (revealDealer) {
                for (const Card& c : dh.cards) std::cout << c << " ";
                std::cout << "(" << dh.getScore() << " очков)";
            }
            else {
                if (!dh.cards.empty()) std::cout << dh.cards[0] << " ??";
                else std::cout << "??";
            }
        }
        std::cout << "\nИгрок:\n";
        for (size_t i = 0; i < player->handCount(); ++i) {
            const Hand& ph = player->getHand(i);
            std::cout << "  Рука " << i + 1 << ": ";
            for (const Card& c : ph.cards) std::cout << c << " ";
            std::cout << "(" << ph.getScore() << " очков)";
            if (ph.isBlackjack()) std::cout << " BLACKJACK!";
            std::cout << "\n";
        }
        std::cout << "====================\n";
    }
};

void demoAdapter() {
    std::cout << "\n========== ДЕМОНСТРАЦИЯ ПАТТЕРНА АДАПТЕР ==========\n";
    MultiDeck deck(2);
    std::mt19937 rng(std::random_device{}());
    deck.shuffle(rng);

    ClassAdapterMultiDeck classAdapter(2);
    prettyPrint(classAdapter);

    ObjectAdapterMultiDeck objectAdapter(deck);
    prettyPrint(objectAdapter);
    std::cout << "===================================================\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(1251);
#endif

    std::cout << "Добро пожаловать в BlackJack!\n";
    std::cout << "Правила: базовый тип игры, сплит разрешён.\n";

    Game game(10000, 4);

    char again = 'y';
    while (again == 'y' || again == 'Y') {
        game.playRound();
        std::cout << "\nСыграем ещё? (y/n): ";
        std::cin >> again;
    }

    demoAdapter();

    return 0;
}
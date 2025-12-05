#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <memory>
#include <iomanip>
#include <algorithm>

using namespace std;

// 전방 선언들
class Stock;
class Transaction;
class Market;
class Position;
class Trader;
class MarketState;
class NormalState;
class DisruptedState;
class DisruptionDetector;

// ============================================================
// 팀원 A: Stock 클래스
// ============================================================
class Stock {
private:
    string name;
    double currentPrice;
    double previousPrice;
    double volume;
    double averageVolume;

public:
    Stock(const string& name, double initPrice, double initVolume)
        : name(name), currentPrice(initPrice), previousPrice(initPrice),
        volume(initVolume), averageVolume(initVolume) {
    }

    void updatePrice(double newPrice, double newVolume) {
        previousPrice = currentPrice;
        currentPrice = newPrice;
        setVolume(newVolume);
    }

    double getFluctuationRate() const {
        if (previousPrice == 0) return 0.0;
        return (currentPrice - previousPrice) / previousPrice * 100;
    }

    void setVolume(double newVolume) {
        volume = newVolume;
        // EMA 평균 거래량
        averageVolume = averageVolume * 0.95 + newVolume * 0.05;
    }

    double getAverageVolume() const { return averageVolume; }

    double getVolumeRatio() const {
        if (averageVolume == 0) return 0.0;
        return volume / averageVolume;
    }

    string getName() const { return name; }

    double getCurrentPrice() const { return currentPrice; }

    double getPreviousPrice() const { return previousPrice; }

    double getVolume() const { return volume; }
};

// ============================================================
// 팀원 A: Transaction 클래스
// ============================================================
class Transaction {
private:
    string stockName;
    string type;
    int quantity;
    double price;
    double totalAmount;
    bool isGapTrade;
    time_t timestamp;

public:
    Transaction(const string& stockName, const string& type, int quantity, double price, bool isGapTrade = false)
        : stockName(stockName), type(type), quantity(quantity), price(price), isGapTrade(isGapTrade) {
        totalAmount = price * quantity;
        timestamp = time(nullptr);
    }

    void printLog() const {
        cout << "[" << put_time(localtime(&timestamp), "%Y-%m-%d %H:%M:%S") << "] "
            << (isGapTrade ? "[갭] " : "")
            << type << " " << stockName
            << " | 수량: " << quantity
            << " | 가격: " << fixed << setprecision(2) << price
            << " | 총액: " << totalAmount << endl;
    }

    string getType() const { return type; }

    void setType(const string& t) { type = t; }

    void setGapTradeFlag(bool flag) { isGapTrade = flag; }

    string getStockName() const { return stockName; }

    int getQuantity() const { return quantity; }

    double getPrice() const { return price; }

    double getTotalAmount() const { return totalAmount; }

    bool getIsGapTrade() const { return isGapTrade; }

    time_t getTimestamp() const { return timestamp; }
};

// ============================================================
// 팀원 A: Market 클래스
// ============================================================
class Market {
private:
    vector<Stock*> allStocks;
    vector<Transaction> transactionHistory;

public:
    Market() {}

    ~Market() {
        for (Stock* stock : allStocks) {
            delete stock;
        }

        allStocks.clear();
    }

    void addStock(Stock* stock) {
        allStocks.push_back(stock);
    }

    void simulateFluctuation() {
        for (Stock* stock : allStocks) {
            double randomValue = (double)rand() / RAND_MAX;  // 0.0 ~ 1.0
            double changeRate;
            double volumeMultiplier;

            // 시장 변동 시뮬레이션
            if (randomValue < 0.95) {
                // 95% 확률로 정상
                changeRate = ((double)rand() / RAND_MAX) * 0.04 - 0.02;  // -2% ~ +2%
                volumeMultiplier = 0.8 + ((double)rand() / RAND_MAX) * 0.4;
            }

            else {
                // 5% 확률로 블랙스완
                changeRate = ((double)rand() / RAND_MAX) * (-0.20) - 0.10;  // -10% ~ -30%
                volumeMultiplier = 2.0 + ((double)rand() / RAND_MAX) * 2.0;
            }

            double newPrice = stock->getCurrentPrice() * (1.0 + changeRate);

            if (newPrice < 0.01) newPrice = 0.01;

            double newVolume = stock->getAverageVolume() * volumeMultiplier;
            stock->updatePrice(newPrice, newVolume);
        }
    }

    Stock* getStockByName(const string& name) const {
        for (Stock* stock : allStocks) {
            if (stock->getName() == name) {
                return stock;
            }
        }

        return nullptr;
    }

    double getMarketVolatility() const {
        if (allStocks.empty()) return 0.0;

        double sum = 0.0;

        for (Stock* stock : allStocks) {
            sum += stock->getFluctuationRate();
        }

        double mean = sum / allStocks.size();

        double variance = 0.0;

        for (Stock* stock : allStocks) {
            double diff = stock->getFluctuationRate() - mean;
            variance += diff * diff;
        }

        variance /= allStocks.size();

        // 시장 변동성
        return sqrt(variance);  // 0.0 ~ 1.0
    }

    double getAverageVolume() const {
        if (allStocks.empty()) return 0.0;

        double sum = 0.0;

        for (Stock* stock : allStocks) {
            sum += stock->getVolume();
        }

        return sum / allStocks.size();
    }

    void addTransaction(const Transaction& t) {
        transactionHistory.push_back(t);
    }

    void printMarketStatus() const {
        cout << "\n====== 시장 현황 ======" << endl;

        cout << "시장 변동성: " << fixed << setprecision(4)
            << (getMarketVolatility() * 100) << "%" << endl;

        cout << "평균 거래량: " << fixed << setprecision(0)
            << getAverageVolume() << endl;

        cout << "\n[종목별 현황]" << endl;

        for (Stock* stock : allStocks) {
            cout << stock->getName()
                << " | 현재가: " << fixed << setprecision(2) << stock->getCurrentPrice()
                << " | 변동성: " << fixed << setprecision(2) << (stock->getFluctuationRate() * 100) << "%"
                << " | 거래량 비율: " << fixed << setprecision(2) << (stock->getVolumeRatio() * 100) << "%"
                << " | 평균 거래량: " << (long long)stock->getAverageVolume()
                << endl;
        }

        cout << "=======================\n" << endl;
    }

    void printTransactionHistory() const {
        cout << "\n====== 거래 내역 ======" << endl;

        for (const Transaction& t : transactionHistory) {
            t.printLog();
        }

        cout << "=======================\n" << endl;
    }

    const vector<Stock*>& getAllStocks() const { return allStocks; }
    const vector<Transaction>& getTransactionHistory() const { return transactionHistory; }
};

// ============================================================
// 팀원 B: Position 구조체
// ============================================================
struct Position {
    Stock* stock;
    int quantity;
    double avgBuyPrice;
    time_t buyTimestamp;

    // 생성자
    Position(Stock* s = nullptr, int qty = 0, double price = 0.0)
        : stock(s), quantity(qty), avgBuyPrice(price) {
        buyTimestamp = time(nullptr);
    }
};

// ============================================================
// 팀원 B: Trader 클래스
// ============================================================
class Trader {
private:
    string username;
    double cash;
    map<string, Position> portfolio;
    map<string, Position> gapPositions;
    unique_ptr<DisruptionDetector> detector;

public:
    Trader(const string& name, double initialCash)
        : username(name), cash(initialCash) {
        detector = make_unique<DisruptionDetector>();
    }

    bool buy(const string& stockName, int qty, Market& m) {
        if (qty <= 0) return false;

        Stock* stock = m.getStockByName(stockName);

        if (!stock) return false;

        double price = stock->getCurrentPrice();
        double cost = price * qty;

        if (cost > cash) return false;

        // 거래 내역 기록
        Transaction t(stockName, "매수", qty, price, false);
        m.addTransaction(t);

        // 포트폴리오 업데이트 (가중 평균 단가)
        auto it = portfolio.find(stockName);

        if (it == portfolio.end()) {
            portfolio[stockName] = Position(stock, qty, price);
        }

        else {
            Position& pos = it->second;
            int newQty = pos.quantity + qty;
            double newAvg = (pos.avgBuyPrice * pos.quantity + price * qty) / newQty;
            pos.quantity = newQty;
            pos.avgBuyPrice = newAvg;
            pos.buyTimestamp = time(nullptr);
        }

        // 현금 차감
        cash -= cost;

        return true;
    }

    bool sell(const string& stockName, int qty, Market& m) {
        if (qty <= 0) return false;

        auto it = portfolio.find(stockName);

        if (it == portfolio.end()) return false;

        Position& pos = it->second;

        if (qty > pos.quantity) return false;

        Stock* stock = pos.stock ? pos.stock : m.getStockByName(stockName);

        if (!stock) return false;

        double price = stock->getCurrentPrice();

        // 거래 내역 기록
        Transaction t(stockName, "청산", qty, price, false);
        m.addTransaction(t);

        double revenue = price * qty;

        // 포지션 및 현금 업데이트
        pos.quantity -= qty;

        if (pos.quantity == 0) {
            portfolio.erase(it);
        }

        cash += revenue;

        return true;
    }

    void autoTrade(Market& m) {
        if (!detector) return;

        // 1) 시장 분석
        detector->analyzeMarket(m);

        // 로그
        cout << "[자동매매] 현재 상태: " << detector->getCurrentStateName()
            << " | DisruptionScore: " << fixed << setprecision(2) << detector->getDisruptionScore() << endl;

        // 2) 현재 상태에 따른 전략 실행
        detector->executeStrategy(*this, m);
    }

    bool buyGapPosition(const string& stockName, int qty, Market& m) {
        if (qty <= 0) return false;

        Stock* stock = m.getStockByName(stockName);

        if (!stock) return false;

        double price = stock->getCurrentPrice();
        double cost = price * qty;

        if (cost > cash) return false;

        auto it = gapPositions.find(stockName);

        if (it == gapPositions.end()) {
            gapPositions[stockName] = Position(stock, qty, price);
        }

        else {
            Position& pos = it->second;
            int newQty = pos.quantity + qty;
            double newAvg = (pos.avgBuyPrice * pos.quantity + price * qty) / newQty;
            pos.quantity = newQty;
            pos.avgBuyPrice = newAvg;
            pos.buyTimestamp = time(nullptr);
        }

        Transaction t(stockName, "갭 매수", qty, price, true);
        m.addTransaction(t);

        cash -= cost;

        return true;
    }

    void closeAllGapPositions(Market& m) {
        // 키를 복사해두고 순회 중 맵을 수정
        vector<string> keys;
        keys.reserve(gapPositions.size());

        for (const auto& kv : gapPositions) {
            keys.push_back(kv.first);
        }

        for (const string& name : keys) {
            closeGapPosition(name, m);
        }
    }

    bool closeGapPosition(const string& stockName, Market& m) {
        auto it = gapPositions.find(stockName);

        if (it == gapPositions.end()) return false;

        Position& pos = it->second;

        if (pos.quantity <= 0) return false;

        Stock* stock = pos.stock ? pos.stock : m.getStockByName(stockName);

        if (!stock) return false;

        int qty = pos.quantity;
        double price = stock->getCurrentPrice();
        double revenue = price * qty;

        Transaction t(stockName, "갭 청산", qty, price, true);
        m.addTransaction(t);
        gapPositions.erase(it);

        cash += revenue;

        return true;
    }

    bool hasOpenGapPositions() const {
        return !gapPositions.empty();
    }

    int getPositionQuantity(const string& stockName) const {
        int qty = 0;
        auto itNormal = portfolio.find(stockName);

        if (itNormal != portfolio.end()) {
            qty += itNormal->second.quantity;
        }

        auto itGap = gapPositions.find(stockName);

        if (itGap != gapPositions.end()) {
            qty += itGap->second.quantity;
        }

        return qty;
    }

    double getTotalAssetValue(Market& m) const {
        double total = cash;

        // 일반 포트폴리오 가치
        for (const auto& kv : portfolio) {
            const string& name = kv.first;
            const Position& pos = kv.second;
            Stock* stock = pos.stock ? pos.stock : m.getStockByName(name);
            if (!stock) continue;
            total += stock->getCurrentPrice() * pos.quantity;
        }

        // 갭 포지션 가치
        for (const auto& kv : gapPositions) {
            const string& name = kv.first;
            const Position& pos = kv.second;
            Stock* stock = pos.stock ? pos.stock : m.getStockByName(name);
            if (!stock) continue;
            total += stock->getCurrentPrice() * pos.quantity;
        }

        return total;
    }

    double getGapPositionProfit(const string& stockName, Market& m) const {
        auto it = gapPositions.find(stockName);

        if (it == gapPositions.end()) return 0.0;

        const Position& pos = it->second;

        if (pos.quantity <= 0 || pos.avgBuyPrice <= 0.0) return 0.0;

        Stock* stock = pos.stock ? pos.stock : m.getStockByName(stockName);

        if (!stock) return 0.0;

        double currentPrice = stock->getCurrentPrice();

        // 수익률 = (현재가 - 평균 매수가) / 평균 매수가
        double profitRate = (currentPrice - pos.avgBuyPrice) / pos.avgBuyPrice;

        return profitRate;
    }

    double getCash() const {
        return cash;
    }

    const map<string, Position>& getGapPositions() const {
        return gapPositions;
    }

    int getGapPositionCount() const {
        return static_cast<int>(gapPositions.size());
    }

    // 포트폴리오 출력
    const map<string, Position>& getPortfolio() const { return portfolio; }
};

// ============================================================
// 팀원 C: MarketState 추상 클래스
// ============================================================
class MarketState {
public:
    virtual void handle(Trader& t, Market& m) = 0;
    virtual string getStateName() const = 0;
    virtual ~MarketState() {}
};

// ============================================================
// 팀원 C: NormalState 클래스
// ============================================================
class NormalState : public MarketState {
private:
    static constexpr double TARGET_PROFIT_RATE = 0.10;
    static constexpr int MIN_HOLD_SECONDS = 86400;  // 최소 보유 시간 (86400초 = 1일)
    static constexpr double TAKE_PROFIT_RATE = 0.15;  // 리밸런싱용 익절 기준 (+15%)
    static constexpr double MAX_POSITION_RATIO = 0.30;  // 한 종목 최대 비중 (30%)
    static constexpr double MIN_CASH_RATIO = 0.20;  // 최소 현금 비중 유지(20%)
    static constexpr double NEW_INVEST_RATIO = 0.05;  // 신규 매수 허용 비중 (전체 자산의 5%)
    static constexpr int MAX_NEW_TARGETS = 3;  // 신규 매수 타겟 최대 개수

public:
    void handle(Trader& t, Market& m) {
        // 익절 (+10%) 또는 손절(-20%)
        // 1) 매수 전 사전 리스크 체크하여 포지션 청산
        vector<string> toClosePre;
        time_t now = time(nullptr);

        for (const auto& kv : t.getGapPositions()) {
            const string& name = kv.first;
            const Position& pos = kv.second;

            // 1) 최소 보유 시간 조건: 너무 최근에 산 포지션은 청산 금지
            if (now - pos.buyTimestamp < MIN_HOLD_SECONDS) {
                // 방금 산 포지션 -> 청산 대상에서 제외
                continue;
            }

            double profitRate = t.getGapPositionProfit(name, m);

            if (profitRate >= 0.10) toClosePre.push_back(name);  // 익절

            else if (profitRate <= -0.20) toClosePre.push_back(name);  // 손절
        }

        for (const string& name : toClosePre) {
            cout << "[NormalState][이전] 갭 포지션 청산: " << name
                << " (수익률: " << fixed << setprecision(2)
                << t.getGapPositionProfit(name, m) * 100 << "%)\n";
            t.closeGapPosition(name, m);
        }

        // 2) 정상일 때 갭 포지션 순회 -> 목표 수익률 달성 시 청산 등 핵심 전략 우선 수행 
        checkGapPositionRecovery(t, m);

        // 3) 추가 전략 (예: 보수적 리밸런싱 등) 필요 시 conservativeRebalance 호출
        conservativeRebalance(t, m);

        // 4) 매수 후 사후 리스크 체크하여 조건 달성한 포지션 청산
        vector<string> toClosePost;
        time_t now = time(nullptr);

        for (const auto& kv : t.getGapPositions()) {
            const string& name = kv.first;
            const Position& pos = kv.second;

            // 최소 보유 시간: 너무 최근에 산 포지션은 청산 금지
            if (now - pos.buyTimestamp < MIN_HOLD_SECONDS) {
                // 방금 산 포지션 -> 청산 대상에서 제외
                continue;
            }

            double profitRate = t.getGapPositionProfit(name, m);

            if (profitRate >= 0.10) toClosePost.push_back(name);  // 익절

            else if (profitRate <= -0.20) toClosePost.push_back(name);  // 손절
        }

        for (const string& name : toClosePost) {
            cout << "[NormalState][이후] 갭 포지션 청산: " << name
                << " (수익률: " << fixed << setprecision(2)
                << t.getGapPositionProfit(name, m) * 100 << "%)\n";
            t.closeGapPosition(name, m);
        }
    }

    string getStateName() const override { return "NormalState"; }

    void checkGapPositionRecovery(Trader& t, Market& m) {
        // 갭 포지션 순회 -> 목표 수익률 달성 시 청산
        vector<string> toClose;

        for (const auto& kv : t.getGapPositions()) {
            const string& name = kv.first;
            double profitRate = t.getGapPositionProfit(name, m);

            if (profitRate >= TARGET_PROFIT_RATE) {
                toClose.push_back(name);
            }
        }

        for (const string& name : toClose) {
            cout << "[NormalState] 갭 포지션 목표 수익 달성: " << name << " 청산 수행" << endl;
            t.closeGapPosition(name, m);
        }
    }

    void conservativeRebalance(Trader& t, Market& m) {
        // 현재 총 자산 (현금 + 포지션 + 갭 포지션)
        double totalAssets = t.getTotalAssetValue(m);
        if (totalAssets <= 0.0) return;

        double currentCash = t.getCash();

        // 1) 과도한 편중 / 익절 검사 -> 매도할 목록 수집
        struct SellOrder { string name; int qty; double reasonScore; };
        vector<SellOrder> sells;

        // 2) 포트폴리오 접근 (getPortfolio()가 존재하므로 편리)
        const auto& portfolio = t.getPortfolio();
        for (const auto& kv : portfolio) {
            const string& name = kv.first;
            const Position& pos = kv.second;
            Stock* stock = pos.stock ? pos.stock : m.getStockByName(name);

            if (!stock) continue;

            double price = stock->getCurrentPrice();
            double posValue = price * pos.quantity;
            double posRatio = posValue / totalAssets;

            // 과도한 편중: (현재 비중 > MAX_POSITION_RATIO)면 초과분 매도
            if (posRatio > MAX_POSITION_RATIO) {
                double targetValue = MAX_POSITION_RATIO * totalAssets;
                double excessValue = posValue - targetValue;
                int sellQty = static_cast<int>(floor(excessValue / price));

                if (sellQty > 0) {
                    sells.push_back({ name, sellQty, 1.0 });  // 우선순위: reasonScore 1.0 (높음)
                }
            }

            // 익절: (평균 매수가 대비 수익률 >= TAKE_PROFIT_RATE)면 절반 매도
            if (pos.avgBuyPrice > 0.0) {
                double profitRate = (price - pos.avgBuyPrice) / pos.avgBuyPrice;

                if (profitRate >= TAKE_PROFIT_RATE && pos.quantity > 0) {
                    int sellQty = pos.quantity / 2;  // 절반 매도 (보수적)

                    if (sellQty > 0) {
                        sells.push_back({ name, sellQty, 0.9 });  // 우선 순위: reasonScore 0.9 (약간 낮음)
                    }
                }
            }
        }

        // 3) 매도 실행 (우선순위: reasonScore 내림차순)
        sort(sells.begin(), sells.end(), [](const SellOrder& a, const SellOrder& b) {
            return a.reasonScore > b.reasonScore;
            });

        for (const auto& so : sells) {
            // 매도 전에 현금 비중 확인: 매도는 항상 허용 (현금 늘리므로 그냥 실행)
            bool ok = t.sell(so.name, so.qty, m);

            if (ok) {
                cout << "[NormalState][리밸런싱] 매도 " << so.name << " 수량 = " << so.qty
                    << " 이유 (우선순위 = " << so.reasonScore << ")\n";
                // 업데이트된 현금 및 자산은 t.getCash(), t.getTotalAssetValue(m)로 확인 가능
            }
        }

        // 4) 신규 매수 ? 보수적 기준 (현금 비중 검사)
        // 총 자산 & 현금 재계산
        totalAssets = t.getTotalAssetValue(m);
        currentCash = t.getCash();
        double currentCashRatio = (totalAssets > 0.0) ? (currentCash / totalAssets) : 1.0;

        if (currentCashRatio < MIN_CASH_RATIO) {
            // 이미 현금 비중이 충분하지 않음 -> 신규 매수 중지
            return;
        }

        double maxNewInvest = totalAssets * NEW_INVEST_RATIO;

        // 현금을 너무 소진하지 않도록 보수적으로 사용 (현금 비중 최소 유지)
        double availableCashForBuy = currentCash - MIN_CASH_RATIO * totalAssets;

        if (availableCashForBuy <= 0.0) return;

        double investBudget = min(maxNewInvest, availableCashForBuy);

        if (investBudget < 1.0) return;

        // 후보 종목 선정 - 보수적 조건: 양의 모멘텀, 거래량 비율 적당 (극단적 변동 제외)
        vector<Stock*> candidates;
        for (Stock* s : m.getAllStocks()) {
            if (!s) continue;

            // 이미 포트폴리오에 있는 종목은 제외 (분산 목적)
            if (portfolio.find(s->getName()) != portfolio.end()) continue;

            double fall = s->getFluctuationRate();
            double volRatio = s->getVolumeRatio();

            // 최근 변동이 음수가 아니거나 작고, 거래량 폭증은 아닌 것
            if (fall >= -0.02 && volRatio >= 0.5 && volRatio <= 2.0) {
                candidates.push_back(s);
            }
        }

        // 정렬: 변동률 양호한 쪽 -> 거래량 비율 적당한 것
        sort(candidates.begin(), candidates.end(), [](Stock* a, Stock* b) {
            double ar = a->getFluctuationRate();
            double br = b->getFluctuationRate();

            if (fabs(ar - br) > 1e-9) return ar > br;

            return a->getVolumeRatio() > b->getVolumeRatio();
            });

        // 상위 몇 종목에 균등 분배하여 투자 (최대 3종목)
        int investCount = min(MAX_NEW_TARGETS, static_cast<int>(candidates.size()));

        if (investCount == 0) return;

        double perTargetBudget = investBudget / investCount;

        for (int i = 0; i < investCount; ++i) {
            Stock* s = candidates[i];
            double price = s->getCurrentPrice();

            if (price <= 0.0) continue;

            int qty = static_cast<int>(floor(perTargetBudget / price));

            if (qty <= 0) continue;

            // buyGapPosition을 사용하지 않고 일반 매수로 포트폴리오에 편입 (보수적)
            bool ok = t.buy(s->getName(), qty, m);

            if (ok) {
                cout << "[NormalState][리밸런싱] 매수 " << s->getName() << " 수량 = " << qty
                    << " 예산 = " << static_cast<long long>(perTargetBudget) << endl;
            }
        }
    }
};

// ============================================================
// 팀원 C: DisruptedState 클래스
// ============================================================
class DisruptedState : public MarketState {
private:
    static constexpr double INVESTMENT_RATIO = 0.50;
    static constexpr int MAX_POSITIONS = 3;
    static constexpr int MIN_HOLD_SECONDS = 86400;  // 최소 보유 시간 (86400초 = 1일)
    static constexpr int SPLIT_ROUNDS = 3;  // 한 종목을 몇 회로 쪼개 살지

public:
    void handle(Trader& t, Market& m) {
        // 익절 (+10%) 또는 손절(-20%)
        // 1) 매수 전 사전 리스크 체크하여 포지션 청산
        vector<string> toClosePre;
        time_t now = time(nullptr);

        for (const auto& kv : t.getGapPositions()) {
            const string& name = kv.first;
            const Position& pos = kv.second;

            // 최소 보유 시간 조건: 너무 최근에 산 포지션은 청산 금지
            if (now - pos.buyTimestamp < MIN_HOLD_SECONDS) {
                // 방금 산 포지션 -> 청산 대상에서 제외
                continue;
            }

            double profitRate = t.getGapPositionProfit(name, m);

            if (profitRate >= 0.10) toClosePre.push_back(name);  // 익절

            else if (profitRate <= -0.20) toClosePre.push_back(name);  // 손절
        }

        for (const string& name : toClosePre) {
            cout << "[DisruptedState][이전] 갭 포지션 청산: " << name
                << " (수익률: " << fixed << setprecision(2)
                << t.getGapPositionProfit(name, m) * 100 << "%)\n";
            t.closeGapPosition(name, m);
        }

        // 2) 폭락시 역발상 매수 등 핵심 전략 우선 수행
        executeContrarianBuy(t, m);

        // 3) 추가 전략 (예: 분할매수 등) 필요 시 executeGapTrading 호출
        executeGapTrading(t, m);

        // 4) 매수 후 사후 리스크 체크하여 조건 달성한 포지션 청산
        vector<string> toClosePost;
        time_t now = time(nullptr);

        for (const auto& kv : t.getGapPositions()) {
            const string& name = kv.first;
            const Position& pos = kv.second;

            // 최소 보유 시간: 너무 최근에 산 포지션은 청산 금지
            if (now - pos.buyTimestamp < MIN_HOLD_SECONDS) {
                // 방금 산 포지션 -> 청산 대상에서 제외
                continue;
            }

            double profitRate = t.getGapPositionProfit(name, m);

            if (profitRate >= 0.10) toClosePost.push_back(name);  // 익절

            else if (profitRate <= -0.20) toClosePost.push_back(name);  // 손절
        }

        for (const string& name : toClosePost) {
            cout << "[DisruptedState][이후] 갭 포지션 청산: " << name
                << " (수익률: " << fixed << setprecision(2)
                << t.getGapPositionProfit(name, m) * 100 << "%)\n";
            t.closeGapPosition(name, m);
        }
    }

    string getStateName() const override { return "DisruptedState"; }

    void executeGapTrading(Trader& t, Market& m) {
        if (t.getGapPositionCount() >= MAX_POSITIONS) return;

        map<string, Position> currentGaps = t.getGapPositions();

        vector<Stock*> targets;

        while ((int)currentGaps.size() + (int)targets.size() < MAX_POSITIONS) {
            Stock* s = selectBestTarget(m, currentGaps);

            if (!s) break;

            targets.push_back(s);
            currentGaps[s->getName()] = Position(s, 1, s->getCurrentPrice());
        }

        if (targets.empty()) return;

        // 각 타겟별로 분할 매수 수행
        for (Stock* s : targets) {
            if (!s) continue;

            // 목표 투자금은 남은 타겟 수 (초기에는 targets.size())로 나눠서 계산
            // 한 종목당 투자금은 calculateInvestAmount으로 한 번 구한 뒤 사용
            // 또는 남은 현금 및 남은 Targets 기반으로 동적 재계산
            int remainingTargets = static_cast<int>(targets.size());
            double totalInvest = calculateInvestAmount(t, remainingTargets);

            if (totalInvest < 1.0) continue;

            // 분할 수익
            int rounds = SPLIT_ROUNDS;
            double perRoundBudget = totalInvest / static_cast<double>(rounds);

            for (int r = 0; r < rounds; ++r) {
                // 라운드 별로 시장 변동 반영을 위해 simulateFluctuation() 호출
                m.simulateFluctuation();
                double price = s->getCurrentPrice();

                if (price <= 0.0) break;

                int qty = static_cast<int>(floor(perRoundBudget / price));

                if (qty <= 0) {
                    // 이번 라운드에 살 수량이 없으면 다음 라운드로 이동
                    continue;
                }

                bool ok = t.buyGapPosition(s->getName(), qty, m);

                if (ok) {
                    cout << "[DisruptedState][분할 매수] 성공: (" << (r + 1) << " / " << rounds << ") "
                        << s->getName() << " qty = " << qty << " price = " << fixed << setprecision(2) << price
                        << " 사용된 예산 = " << static_cast<long long>(qty * price)
                        << " | 남은 현금 = " << static_cast<long long>(t.getCash()) << endl;
                }

                else {
                    cout << "[DisruptedState][분할 매수] 실패: " << s->getName()
                        << " 라운드: " << (r + 1) << " | 현금: " << static_cast<long long>(t.getCash()) << endl;
                    // 잔고 부족이면 더 이상 이 종목에 대해 시도하지 않음
                    break;
                }

                // 만약 시뮬레이션에서 라운드마다 가격 변화를 반영하려면
                // m.simulateFluctuation(); 또는 외부 루프에서 호출
            }
        }
    }

    void executeContrarianBuy(Trader& t, Market& m) {
        // 역발상 매수
        // 1) 현재 가능한 타겟 목록을 우선 찾는다 (중복 없이 MAX_POSITIONS까지)
        map<string, Position> currentGapPositions = t.getGapPositions();
        vector<Stock*> targets;

        // 반복적으로 selectBestTarget를 호출
        while ((int)currentGapPositions.size() + (int)targets.size() < MAX_POSITIONS) {
            Stock* s = selectBestTarget(m, currentGapPositions);

            if (!s) break;

            targets.push_back(s);

            // 임시로 마킹하기 위해 currentGaps에 추가 (수량 1, 가격 placeholder)
            currentGapPositions[s->getName()] = Position(s, 1, s->getCurrentPrice());
        }

        if (targets.empty()) {
            // 타겟 없음
            return;
        }

        // 2) 투자금 계산
        int targetCount = static_cast<int>(targets.size());
        double investPerTarget = calculateInvestAmount(t, targetCount);

        if (investPerTarget < 1.0) return;

        // 3) 각각 종목에 대해 매수 수량 계산 및 매수 실행 (정수 수량)
        for (Stock* s : targets) {
            double price = s->getCurrentPrice();
            int qty = static_cast<int>(floor(investPerTarget / price));

            if (qty <= 0) continue;

            bool ok = t.buyGapPosition(s->getName(), qty, m);

            if (ok) {
                cout << "[DisruptedState] 역발상 매수: " << s->getName() << " 수량: " << qty
                    << " 가격: " << fixed << setprecision(2) << price << endl;
            }
        }
    }

    Stock* selectBestTarget(Market& m, const map<string, Position>& currentGapPositions) {
        // 역발상 매수 대상 선정 조건: 가격 하락률 < -15% & 거래량 비율 > 2.0 (200%) & 현재 갭 포지션 수 < 3
        // 우선 순위: 하락률 (최대) -> 거래량 비율 (최대) -> 기존 미보유
        Stock* best = nullptr;
        double bestFall = 0.0;
        double bestVolRatio = 0.0;

        for (Stock* s : m.getAllStocks()) {
            if (!s) continue;

            const string& name = s->getName();

            // 이미 보유한 갭 포지션 제외
            if (currentGapPositions.find(name) != currentGapPositions.end()) continue;

            double fall = s->getFluctuationRate();
            double volRatio = s->getVolumeRatio();

            if (fall < -0.15 && volRatio > 2.0) {
                if (best == nullptr || fall < bestFall || (fabs(fall - bestFall) < 1e-9 && volRatio > bestVolRatio)) {
                    best = s;
                    bestFall = fall;
                    bestVolRatio = volRatio;
                }
            }
        }

        return best;
    }

    double calculateInvestAmount(const Trader& t, int targets) {
        if (targets <= 0) return 0.0;

        double cash = t.getCash();

        return (cash * INVESTMENT_RATIO) / static_cast<double>(targets);
    }
};

// ============================================================
// 팀원 C: DisruptionDetector 클래스
// ============================================================
class DisruptionDetector {
private:
    unique_ptr<MarketState> currentState;
    double disruptionScore;
    static constexpr double THRESHOLD = 70.0;
    static constexpr double RECOVERY_THRESHOLD = 50.0;
    double previousScore;

public:
    DisruptionDetector()
        : currentState(nullptr), disruptionScore(0.0), previousScore(0.0) {
        // 초기 상태는 NormalState
        currentState = make_unique<NormalState>();
    }

    void analyzeMarket(Market& m) {
        previousScore = disruptionScore;
        disruptionScore = calculateScore(m);

        // 상태 전환 로직
        if (disruptionScore > THRESHOLD) {
            // disruptionScore > 70 -> DisruptedState로 전환
            if (getCurrentStateName() != "DisruptedState") {
                changeState(new DisruptedState());
                cout << "[DisruptionDetector] 상태 전환 -> DisruptedState" << endl;
            }
        }

        else if (disruptionScore < RECOVERY_THRESHOLD) {
            // disruptionScore < 50 -> NormalState로 복귀
            if (getCurrentStateName() != "NormalState") {
                changeState(new NormalState());
                cout << "[DisruptionDetector] 상태 전환 -> NormalState" << endl;
            }
        }

        else {
            // 50 <= disruptionScore <= 70: 현재 상태 유지
        }
    }

    void changeState(MarketState* newState) {
        if (!newState) return;

        currentState.reset(newState);
    }

    void executeStrategy(Trader& t, Market& m) {
        if (currentState) {
            currentState->handle(t, m);
        }
    }

    double calculateScore(Market& m) const {
        // 위험도 계산: disruptionScore = (현재 거래량 / 평균 거래량) x 변동성 x 1000
        // 현재 거래량 / 평균 거래량은 최대 거래량 비율을 사용하여 가장 과도한 종목을 잡음
        const vector<Stock*>& stocks = m.getAllStocks();
        if (stocks.empty()) return 0.0;


        double maxVolRatio = 0.0;

        for (Stock* s : stocks) {
            double vr = s->getVolumeRatio();

            if (vr > maxVolRatio) maxVolRatio = vr;
        }

        double volatility = m.getMarketVolatility();
        double score = maxVolRatio * volatility * 1000.0;

        return score;
    }

    bool checkRecovery() const {
        return disruptionScore < RECOVERY_THRESHOLD;
    }

    double getDisruptionScore() const {
        return disruptionScore;
    }

    bool isDisrupted() const {
        return disruptionScore > THRESHOLD;
    }

    string getCurrentStateName() const {
        if (currentState) return currentState->getStateName();

        return "Unknown";
    }
};

// ============================================================
// Main (테스트용)
// ============================================================
int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    cout << "==============================" << endl;
    cout << "     [주식 거래 프로그램]     " << endl;
    cout << "==============================\n" << endl;

    // 팀원 A: Market, Stock 테스트
    Market market;
    market.addStock(new Stock("삼성전자", 70000.0, 1000000.0));
    market.addStock(new Stock("SK하이닉스", 130000.0, 500000.0));
    market.addStock(new Stock("네이버", 200000.0, 300000.0));
    market.addStock(new Stock("카카오", 50000.0, 800000.0));
    market.addStock(new Stock("LG에너지솔루션", 400000.0, 200000.0));

    cout << "[초기 상태]" << endl;
    market.printMarketStatus();

    // Trader 생성 (예시)
    Trader trader("F team trader", 10000000.0);  // 초기 현금 1천만 원 (단위 가정)

    cout << "[자동매매 10일]" << endl;

    for (int day = 1; day <= 10; ++day) {
        cout << "--- [Day " << day << "]---" << endl;
        market.simulateFluctuation();
        market.printMarketStatus();

        // 팀원 B, C: Trader 테스트
        // Trader 자동매매 (매일 한 번)
        trader.autoTrade(market);
        cout << "[현금]: " << fixed << setprecision(0) << trader.getCash()
            << " | [전체 자산 평가]: " << fixed << setprecision(0) << trader.getTotalAssetValue(market) << "\n" << endl;
    }

    cout << "\n====== [최종 거래 내역] ======" << endl;
    market.printTransactionHistory();

    return 0;
}
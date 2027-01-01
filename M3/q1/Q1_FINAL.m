clear; clc; close all;
% Global constant for mean essential expenditure across all groups, source:
% US BLS
mean_exp = 60686;
%% ============================================================
% Q1 REGRESSION MODELS & FEATURE WEIGHTING
% ============================================================

% ==========================================
% 1. Linear Regression: Expenditure vs. Income
% ==========================================
income = readtable("income.csv");
income_model = fitlm(income, "Exp ~ Income"); % fit linear model
disp("Income model: Exp ~ Income");
disp(income_model);
disp(income_model.Coefficients);

b0 = income_model.Coefficients.Estimate(1); %intercept
b1 = income_model.Coefficients.Estimate(2); %slope

% generate a continuous sequence of income values for smooth plotting
income_seq = (7500:7500:250000)';
new_income = table(income_seq, 'VariableNames', {'Income'});
% predict expenditures across the sequence and calculate 95% Confidence
% Intervals
[yfit_inc, yCI_inc] = predict(income_model, new_income(:,{'Income'}), 'Alpha', 0.05);
pred_income = [new_income table(yfit_inc, yCI_inc(:,1), yCI_inc(:,2), ...
    'VariableNames', {'fit','lwr','upr'})];

figure('Name', 'Prediction: Income'); hold on;
x_inc = pred_income.Income;
fill([x_inc; flipud(x_inc)], [pred_income.lwr; flipud(pred_income.upr)], 1, ...
    'FaceAlpha', 0.2, 'EdgeColor', 'none');
plot(pred_income.Income, pred_income.fit, 'LineWidth', 1.5);
scatter(income.Income, income.Exp, 35, 'filled');
xlabel("Income"); ylabel("Exp");
title("Exp ~ Income (centered intercept at mean\_exp)");
grid on; hold off;

% ==========================================
% 2. Linear Regression: Expenditure vs. Urban Consumer Unit Size
% ==========================================
% this is evaluated but ultimately not used in the final model due to low R^2/high p-value.
urban = readtable("urban consumer size.csv");
urban_model = fitlm(urban, "Exp ~ UCU");
disp("Urban model: Exp ~ UCU");
disp(urban_model);

% ==========================================
% 3. Logarithmic Regression: Expenditure vs. Household Size
% ==========================================
% Test 1: Standard Linear Model
family = readtable("family size.csv");
family_model1 = fitlm(family, "Exp ~ FS");
disp("Family model 1: Exp ~ FS");
disp(family_model1);
disp(family_model1.Coefficients);
% Test 2: Logarithmic Model (Chosen for better fit/economies of scale)
family.logFS = log(family.FS);
family_model2 = fitlm(family, "Exp ~ logFS");
disp("Family model 2: Exp ~ log(FS)");
disp(family_model2);
disp(family_model2.Coefficients);
% prediction and Plotting for Family Size (Log)
fs_seq = linspace(min(family.FS), max(family.FS), 50)';
new_family = table(fs_seq, log(fs_seq), 'VariableNames', {'FS', 'logFS'});
[yfit_fs, yCI_fs] = predict(family_model2, new_family(:,{'logFS'}), 'Alpha', 0.05);
pred_family = [new_family table(yfit_fs, yCI_fs(:,1), yCI_fs(:,2), ...
    'VariableNames', {'fit','lwr','upr'})];

figure('Name', 'Prediction: Family Size (Log)'); hold on;
x_fs = pred_family.FS;
% plot the 95% confidence interval shaded band
fill([x_fs; flipud(x_fs)], [pred_family.lwr; flipud(pred_family.upr)], 1, ...
    'FaceAlpha', 0.2, 'EdgeColor', 'none');
% plot the regression line
plot(pred_family.FS, pred_family.fit, 'LineWidth', 1.5);
% overlay the original scatter data
scatter(family.FS, family.Exp, 35, 'filled');
xlabel("Family Size (Persons)"); ylabel("Expenditure ($)");
title("Exp ~ log(FS) (Logarithmic Regression)");
grid on; hold off;

% ==========================================
% 4. Categorical Analysis: Race (Welch Tests)
% ==========================================
% we use Welch's t-test because the variances and sample sizes between groups are unequal.
race = readtable("race.csv");
race.SD   = race.SE .* sqrt(race.N); % standard deviation from standard error
grp = string(race.Group);

white = race(grp == "White", :);
asian = race(grp == "Asian", :);
black = race(grp == "Black", :);

disp("Welch tests (two-sided p-values) USING tcdf:");
res_WA = welch_test_tcdf(white.Mean, white.SD, white.N, asian.Mean, asian.SD, asian.N);
disp("White vs Asian"); disp(res_WA);

res_WB = welch_test_tcdf(white.Mean, white.SD, white.N, black.Mean, black.SD, black.N);
disp("White vs Black"); disp(res_WB);

res_AB = welch_test_tcdf(asian.Mean, asian.SD, asian.N, black.Mean, black.SD, black.N);
disp("Asian vs Black"); disp(res_AB);

% ==========================================
% 5. Quadratic Regression: Expenditure vs. Age
% ==========================================
% uses a polynomial (Age^2) for inverted U-shape of spending over lifetime
age_clean = readtable("age.csv");
age_clean.Age2 = age_clean.Age.^2;
age_model = fitlm(age_clean, "Exp ~ Age + Age2");
disp("Age model: Exp ~ Age + Age^2 (manual Age2)");
disp(age_model);
disp(age_model.Coefficients);

% prediction and plotting
age_seq = linspace(min(age_clean.Age), max(age_clean.Age), 20)';
new_age = table(age_seq, age_seq.^2, 'VariableNames', {'Age','Age2'});
[yfit_age, yCI_age] = predict(age_model, new_age, 'Alpha', 0.05);
pred_age = [new_age table(yfit_age, yCI_age(:,1), yCI_age(:,2), ...
    'VariableNames', {'fit','lwr','upr'})];

figure('Name', 'Prediction: Age'); hold on;
x_age = pred_age.Age;
fill([x_age; flipud(x_age)], [pred_age.lwr; flipud(pred_age.upr)], 1, ...
    'FaceAlpha', 0.2, 'EdgeColor', 'none');
plot(pred_age.Age, pred_age.fit, 'LineWidth', 1.5);
scatter(age_clean.Age, age_clean.Exp, 35, 'filled');
xlabel("Age"); ylabel("Exp");
title("Exp ~ Age + Age^2 (manual Age2)");
grid on; hold off;

% ==========================================
% 6. RESIDUAL ANALYSIS & VALIDATION
% ==========================================

% residuals vs. fitted (check for homoscedasticity)
figure('Name', 'Validation: Residuals vs Fitted', 'Position', [100, 100, 900, 700]);

subplot(2,2,1);
plotResiduals(income_model, 'fitted');
title('Income Model: Residuals vs Fitted');
grid on;

subplot(2,2,2);
plotResiduals(age_model, 'fitted');
title('Age Model (Quad): Residuals vs Fitted');
grid on;

subplot(2,2,3);
plotResiduals(family_model2, 'fitted');
title('Family Size (Log): Residuals vs Fitted');
grid on;

subplot(2,2,4);
plotResiduals(urban_model, 'fitted');
title('Urban Consumer Size: Residuals vs Fitted');
grid on;

% normality probability plots
figure('Name', 'Validation: Normal Probability', 'Position', [150, 150, 900, 700]);

subplot(2,2,1);
plotResiduals(income_model, 'probability');
title('Income Model: Normal Probability');
grid on;

subplot(2,2,2);
plotResiduals(age_model, 'probability');
title('Age Model (Quad): Normal Probability');
grid on;

subplot(2,2,3);
plotResiduals(family_model2, 'probability');
title('Family Size (Log): Normal Probability');
grid on;

subplot(2,2,4);
plotResiduals(urban_model, 'probability');
title('Urban Consumer Size: Normal Probability');
grid on;

% ---------------------------------------------------------
% 7. CALCULATE FEATURE WEIGHTS
% ---------------------------------------------------------
% divide range of predicted expenditures for each category by global mean
% expenditure for relative importance
r_income = (max(income.Exp) - min(income.Exp)) / mean_exp;
r_race   = (73924 - 47622) / mean_exp;
r_age    = (max(age_clean.Exp) - min(age_clean.Exp)) / mean_exp;
r_family = (max(family.Exp) - min(family.Exp)) / mean_exp;

% Normalize weights so they sum to 1.0
r_total = r_income + r_race + r_age + r_family;
w_income = r_income / r_total;
w_race   = r_race   / r_total;
w_age    = r_age    / r_total;
w_family = r_family / r_total;

weights = table(w_income, w_race, w_age, w_family, ...
    'VariableNames', {'w_income','w_race','w_age','w_family'});

disp("Weights (sum should be 1):");
disp(weights);
disp("Sum of weights:");
disp(w_income + w_race +  w_age + w_family);

% LOCAL FUNCTIONS
function out = welch_test_tcdf(m1, sd1, n1, m2, sd2, n2)
% calculates the t-statistic and degrees of freedom for two samples with unequal variance
    se_diff = sqrt(sd1.^2./n1 + sd2.^2./n2);
    t_stat  = (m1 - m2) ./ se_diff;
    a = sd1.^2./n1;
    b = sd2.^2./n2;
    df = (a + b).^2 ./ ( (a.^2)./(n1 - 1) + (b.^2)./(n2 - 1) );
    p_value = 2 * tcdf(-abs(t_stat), df);
    out = struct('t', t_stat, 'df', df, 'p', p_value);
end



%% ============================================================
% Q1 Model Script
% This section tests the model on a single, defined user profile.
% ============================================================

% ---------------------------------------------------------
% 1. Download/Load State Tax Tables and Weights
% ---------------------------------------------------------
% Uses the 2025 Tax Foundation State Individual Income Tax dataset.
cache_path = 'taxfoundation_state_2025.xlsx';
df_state = load_state_tax_tables(cache_path, false);



% ---------------------------------------------------------
% 2. Define Household Profile
% ---------------------------------------------------------
income = 300000;
state_name = 'Pennsylvania';
filing_status = 'married_joint';
household_size = 4;
race = 'Asian';
age = 51;

% ---------------------------------------------------------
% 3. Calculate Tax, SNAP, and Disposable Income
% ---------------------------------------------------------
result = tax_snap_and_disposable_summary( ...
    income, state_name, filing_status, household_size, race, age, df_state, true);

% ---------------------------------------------------------
% 4. Print Tax and SNAP Results
% ---------------------------------------------------------
fprintf('\n--- FINANCIAL SUMMARY ---\n');
fprintf('Income: $%.0f\n', result.income);
fprintf('Taxes: Federal = $%.2f, State = $%.2f, Total = $%.2f\n', ...
    result.taxes.federal, result.taxes.state, result.taxes.total);

if result.include_snap
    fprintf('SNAP eligible?: %s\n', mat2str(logical(result.snap.eligible)));
    fprintf('SNAP monthly benefit: $%.0f\n', result.snap.benefit_monthly);
    fprintf('SNAP annual (cash-equivalent): $%.2f\n', result.snap_annual_cash_equivalent);
end

fprintf('Disposable income (income - taxes + SNAP): $%.2f\n', result.disposable_income);

% ---------------------------------------------------------
% 5. Calculate Necessary Expenditures (Regression Model)
% ---------------------------------------------------------
% --- CONSTANTS: Race Model (Mean Expenditures) ---
% Derived from Welch tests on race data mapping demographic groups to mean expenditure.
MEAN_EXP_AFRICAN_AMERICAN = 47622;
MEAN_EXP_ASIAN = 73924;
MEAN_EXP_WHITE_OTHER = 61982;

% --- CONSTANTS: Age Model (Polynomial: Exp ~ Age + Age^2) ---
% Derived from 'fitlm(age_clean, "Exp ~ Age + Age2")'
AGE_INTERCEPT = -13670;
AGE_COEF_LINEAR = 3275;
AGE_COEF_SQUARED = -31.9;

% --- CONSTANTS: Household Size Model (Logarithmic: Exp ~ logFS) ---
% Derived from 'fitlm(family, "Exp ~ logFS")'
HH_INTERCEPT = 40647;
HH_COEF_LOG = 27346;

% --- CONSTANTS: Income Model (Linear: Exp ~ Income) ---
% Derived from 'fitlm(income, "Exp ~ Income")'
INC_INTERCEPT = 27680;
INC_SLOPE = 0.341;

% --- CONSTANTS: Model Weights ---
% Weights calculated proportionally by comparing the range of expenditures 
% within each category divided by the global mean expenditure.
% Sum of weights = 1.0
WEIGHT_INCOME = 0.44591;
WEIGHT_RACE   = 0.13727;
WEIGHT_AGE    = 0.18920;
WEIGHT_HH     = 0.22762;

fprintf('\n--- EXPENDITURE ESTIMATION ---\n');

% calculate individual feature expenditure predictions
expenditure_race = 0;
if strcmp(result.race, 'African American')
    expenditure_race = MEAN_EXP_AFRICAN_AMERICAN;
elseif strcmp(result.race, 'Asian')
    expenditure_race = MEAN_EXP_ASIAN;
elseif strcmp(result.race, 'White/Other')
    expenditure_race = MEAN_EXP_WHITE_OTHER;
end

expenditure_age = AGE_INTERCEPT + (AGE_COEF_LINEAR * result.age) + (AGE_COEF_SQUARED * (result.age^2));
expenditure_household_size = HH_INTERCEPT + (HH_COEF_LOG * log(result.household_size));
expenditure_income = INC_INTERCEPT + (INC_SLOPE * result.income);

% combine predictions using the derived weights
total_expenditure = (WEIGHT_INCOME * expenditure_income) + ...
                    (WEIGHT_RACE * expenditure_race) + ...
                    (WEIGHT_AGE * expenditure_age) + ...
                    (WEIGHT_HH * expenditure_household_size);

fprintf('\n--- EXPENDITURE ESTIMATION ---\n');
fprintf('Total Necessary Expenditure = $%.2f\n', total_expenditure);
fprintf('Total Disposable Income (after expenses) = $%.2f\n', result.disposable_income - total_expenditure);


%% ============================================================
% FEDERAL INCOME TAX FUNCTIONS (TY2025)
% ============================================================
function brackets = get_federal_brackets(status)
    % returns TY2025 Federal Brackets as [TopBracket, MarginalRate] based
    % on filing status
    switch lower(status)
        case 'single'
            brackets = [11925, 0.10; 48475, 0.12; 103350, 0.22; 197300, 0.24; 250525, 0.32; 626350, 0.35; Inf, 0.37];
        case {'married_joint', 'mfj'}
            brackets = [23850, 0.10; 96950, 0.12; 206700, 0.22; 394600, 0.24; 501050, 0.32; 751600, 0.35; Inf, 0.37];
        case 'married_separate'
            brackets = [11925, 0.10; 48475, 0.12; 103350, 0.22; 197300, 0.24; 250525, 0.32; 375800, 0.35; Inf, 0.37];
        case 'head'
            brackets = [17000, 0.10; 64850, 0.12; 103350, 0.22; 197300, 0.24; 250500, 0.32; 626350, 0.35; Inf, 0.37];
        otherwise
            error('Unknown filing_status: %s', status);
    end
end

function std_deduction = get_federal_std_deduction(status)
    % returns TY2025 Federal Standard Deduction based on filing status
    switch lower(status)
        case 'single'
            std_deduction = 15750;
        case {'married_joint', 'mfj'}
            std_deduction = 31500;
        case 'married_separate'
            std_deduction = 15750;
        case 'head'
            std_deduction = 23625;
        otherwise
            error('Unknown filing_status: %s', status);
    end
end

function tax = tax_from_brackets(taxable_income, brackets)
    % progressively calculates tax by cascading income through marginal rate brackets
    if taxable_income <= 0
        tax = 0.0;
        return;
    end
    tax = 0.0;
    prev_top = 0.0;
    for i = 1:size(brackets, 1)
        top = brackets(i, 1);
        rate = brackets(i, 2);
        
        if isinf(top)%top bracket (no upper limit)
            tax = tax + (taxable_income - prev_top) * rate;
            break;
        end
        if taxable_income > top % income exceeds this bracket, pay max for this tier
            tax = tax + (top - prev_top) * rate;
            prev_top = top;
        else % income ends in this bracket, pay marginal rate on remainder
            tax = tax + (taxable_income - prev_top) * rate;
            break;
        end
    end
    tax = max(0.0, tax);
end

function tax = federal_income_tax_2025(gross_income, filing_status)
    % top-level Federal Income Tax calculation
    std_deduction = get_federal_std_deduction(filing_status);
    brackets = get_federal_brackets(filing_status);
    taxable = max(0.0, gross_income - std_deduction);
    tax = tax_from_brackets(taxable, brackets);
end


%% ============================================================
% STATE INCOME TAX FUNCTIONS (TY2025)
% ============================================================
function df_state = load_state_tax_tables(cache_path, force_download)
    % downloads and reads the Tax Foundation state brackets workbook into a cell array.
    url = 'https://taxfoundation.org/wp-content/uploads/2025/02/2025-State-Individual-Income-Tax-Rates-and-Brackets-2025.xlsx';
    if force_download || ~isfile(cache_path)
        websave(cache_path, url);
    end
    df_state = readcell(cache_path);
end

function mapped = normalize_input_state(state)
    % Standardizes state names/abbreviations to match Excel sheet text formatting
    aliases = containers.Map(...
        {'al','ak','az','ar','ca','co','ct','de','fl','ga','hi','id','il','in','ia','ks','ky','la','me','md',...
         'ma','mi','mn','ms','mo','mt','ne','nv','nh','nj','nm','ny','nc','nd','oh','ok','or','pa','ri','sc',...
         'sd','tn','tx','ut','vt','va','wa','wv','wi','wy','dc', ...
         'pennsylvania', 'new york', 'california', 'texas', 'florida'}, ... 
        {'Ala.','Alaska','Ariz.','Ark.','Calif.','Colo.','Conn.','Del.','Fla.','Ga.','Hawaii','Idaho','Ill.','Ind.','Iowa','Kan.','Ky.','La.','Maine','Md.',...
         'Mass.','Mich.','Minn.','Miss.','Mo.','Mont.','Neb.','Nev.','N.H.','N.J.','N.M.','N.Y.','N.C.','N.D.','Ohio','Okla.','Ore.','Pa.','R.I.','S.C.',...
         'S.D.','Tenn.','Texas','Utah','Vt.','Va.','Wash.','W. Va.','Wis.','Wyo.','D.C.', ...
         'Pa.', 'N.Y.', 'Calif.', 'Texas', 'Fla.'});
     
    raw_low = lower(strtrim(state));
    if isKey(aliases, raw_low)
        mapped = aliases(raw_low);
    else
        mapped = state;
    end
    
    % s trip footnotes, periods, and extra whitespace
    mapped = lower(strtrim(mapped));
    mapped = regexprep(mapped, '\s*\(.*\)\s*$', '');
    mapped = strrep(mapped, '.', '');
    mapped = regexprep(mapped, '\s+', ' ');
end

function [rates, tops] = get_state_block(df_state, state, filing_status)
    % locates the specific rows and columns for a given state in the Excel cell array
    target = normalize_input_state(state);
    num_rows = size(df_state, 1);
    
    start_idx = -1;
    for i = 1:num_rows
        val = df_state{i, 1};
        if ischar(val) || isstring(val)
            norm_val = normalize_input_state(char(val));
            if strcmp(norm_val, target)
                start_idx = i;
                break;
            end
        end
    end
    
    if start_idx == -1
        error('State ''%s'' not found in sheet.', state);
    end
    
    end_idx = num_rows;
    for i = (start_idx + 1):num_rows
        val = df_state{i, 1};
        if (ischar(val) || isstring(val)) && ~isempty(strtrim(char(val))) && ~any(ismissing(val))
            end_idx = i - 1;
            break;
        end
    end
    
    % Col 2: Single Rates, Col 4: Single Tops | Col 5: MFJ Rates, Col 7: MFJ Tops
    use_mfj = ismember(lower(filing_status), {'married_joint', 'married filing jointly', 'mfj'});
    if use_mfj
        rate_col = 5; top_col = 7;
    else
        rate_col = 2; top_col = 4;
    end
    
    rates = []; tops = [];
    for i = start_idx:end_idx
        r_val = df_state{i, rate_col};
        t_val = df_state{i, top_col};
        
        rate_parsed = parse_rate(r_val);
        if ~isnan(rate_parsed)
            rates(end+1) = rate_parsed; %#ok<AGROW>
        elseif ischar(r_val) && any(strcmpi(strtrim(r_val), {'none', 'no', 'n/a', 'na'}))
            rates = []; 
            tops = [];
            return; % state has no income tax
        end
        
        top_parsed = parse_top(t_val);
        if ~isnan(top_parsed)
            if isempty(tops) || tops(end) ~= top_parsed
                tops(end+1) = top_parsed; %#ok<AGROW>
            end
        end
    end
end

function out = parse_rate(v)
    % converts mixed string/numeric rate entries into a decimal
    out = NaN;
    if isnumeric(v) && ~any(ismissing(v))
        x = double(v);
        if x > 1.0, x = x / 100.0; end
        if x >= 0 && x <= 1, out = x; end
    elseif ischar(v) || isstring(v)
        s = lower(strtrim(char(v)));
        if contains(s, '%')
            s = strrep(strrep(s, '%', ''), ',', '');
            out = str2double(s) / 100.0;
        else
            x = str2double(s);
            if ~isnan(x)
                if x > 1.0, x = x / 100.0; end
                if x >= 0 && x <= 1, out = x; end
            end
        end
    end
end

function out = parse_top(v)
    % extracts bracket maximums from Excel cells
    out = NaN;
    if isnumeric(v) && ~any(ismissing(v))
        out = double(v);
    elseif ischar(v) || isstring(v)
        s = strrep(strtrim(char(v)), ',', '');
        out = str2double(s);
    end
    if ~isnan(out) && (out <= 0 || out >= 10000000)
        out = NaN;
    end
end

function tax = state_income_tax_2025(gross_income, state, df_state, filing_status)
    % top-level State Income Tax calculation
    [rates, tops] = get_state_block(df_state, state, filing_status);
    
    if isempty(rates)
        tax = 0.0;
        return;
    end
    
    if length(rates) == 1
        tax = gross_income * rates(1); % Flat tax states
        return;
    end
    
    n = min(length(tops), length(rates) - 1);
    if n <= 0
        error('Could not align brackets for state=''%s''.', state);
    end
    
    brackets = zeros(n+1, 2);
    for i = 1:n
        brackets(i, :) = [tops(i), rates(i)];
    end
    brackets(n+1, :) = [Inf, rates(n+1)];
    
    tax = tax_from_brackets(gross_income, brackets);
end

function taxes = total_us_income_tax_2025(gross_income, state, filing_status, df_state)
    % Combines Federal and State computations
    fed = federal_income_tax_2025(gross_income, filing_status);
    st = state_income_tax_2025(gross_income, state, df_state, filing_status);
    taxes.federal = fed;
    taxes.state = st;
    taxes.total = fed + st;
end


%% ============================================================
% SNAP FUNCTIONS (FY2026 for 48 States & DC)
% ============================================================
function ded = snap_standard_deduction_fy26_48dc(hh_size)
    % Base deductions based on household size limits for FY26
    if hh_size <= 3
        ded = 209;
    elseif hh_size == 4
        ded = 223;
    elseif hh_size == 5
        ded = 261;
    else
        ded = 299;
    end
end

function val = snap_table_lookup(size, base, addl)
    % Helper to calculate limit values beyond a household size of 8
    if size <= 0
        val = 0;
    elseif size <= 8
        val = base(size);
    else
        val = base(8) + (size - 8) * addl;
    end
end

function res = snap_monthly_benefit_fy26_48dc(annual_gross_income, household_size)
    % limits arrays (indices 1 to 8 map to household sizes)
    SNAP_GROSS_LIMIT = [1696, 2292, 2888, 3483, 4079, 4675, 5271, 5867];
    SNAP_NET_LIMIT = [1305, 1763, 2221, 2680, 3138, 3596, 4055, 4513];
    SNAP_MAX_ALLOT = [298, 546, 785, 994, 1183, 1421, 1571, 1789];
    
    hh = double(household_size);
    gross_monthly = annual_gross_income / 12.0;
    
    % fetch parameters based on household size
    gross_limit = snap_table_lookup(hh, SNAP_GROSS_LIMIT, 596);
    net_limit = snap_table_lookup(hh, SNAP_NET_LIMIT, 459);
    max_allot = snap_table_lookup(hh, SNAP_MAX_ALLOT, 218);
    
    std_ded = snap_standard_deduction_fy26_48dc(hh);
    est_net_monthly = max(0.0, gross_monthly - std_ded);
    
    % gross and net eligibility tests
    eligible = true;
    if gross_monthly > gross_limit
        eligible = false;
    end
    if est_net_monthly > net_limit
        eligible = false;
    end
    
    if ~eligible
        res.eligible = 0.0;
        res.gross_monthly = gross_monthly;
        res.est_net_monthly = est_net_monthly;
        res.max_allotment = max_allot;
        res.benefit_monthly = 0.0;
        return;
    end
    
    % final benefit calculation (Max Allotment minus 30% of Net Monthly Income)
    benefit = max_allot - 0.30 * est_net_monthly;
    benefit = floor(benefit);
    
    % minimum allotment rule for households of 1-2
    if hh <= 2 && benefit > 0 && benefit < 24
        benefit = 24; 
    end
    benefit = max(0.0, benefit);
    
    res.eligible = 1.0;
    res.gross_monthly = gross_monthly;
    res.est_net_monthly = est_net_monthly;
    res.max_allotment = max_allot;
    res.benefit_monthly = benefit;
end


% SUMMARY / ORCHESTRATOR of model

function res = tax_snap_and_disposable_summary(income, state, filing_status, household_size, race, age, df_state, include_snap)
    % aggregates all values to determine final disposable cash
    res.income = income;
    res.race = race;
    res.age = age;
    res.household_size = household_size;
    res.include_snap = include_snap;
    
    res.taxes = total_us_income_tax_2025(income, state, filing_status, df_state);
    
    snap_monthly = 0.0;
    if include_snap
        res.snap = snap_monthly_benefit_fy26_48dc(income, household_size);
        snap_monthly = res.snap.benefit_monthly;
    else
        res.snap = [];
    end
    
    snap_annual = snap_monthly * 12.0;
    res.snap_annual_cash_equivalent = snap_annual;
    
    % Final disposable calculation treats SNAP benefits as cash-equivalent
    res.disposable_income = income - res.taxes.total + snap_annual;
end
% ============================================================
% MULTICOLLINEARITY CHECK (VIF & CORRELATION)
% Ensures our independent variables (Income, Age, HH, Race) do not
% overlap or contain redundant information.
% ============================================================

% 1. create a representative sample dataset
n = 1000; 
sample_income = linspace(20000, 500000, n)';
sample_age = randi([18, 85], n, 1);
sample_hh_size = randi([1, 6], n, 1);

% fix for the error, use randsample for categorical strings
race_categories = {'Black', 'Asian', 'White'};
sample_race_str = randsample(race_categories, n, true)';
sample_race = categorical(sample_race_str);

% convert race to dummy variables
race_dummies = dummyvar(sample_race); 
% drop the last column
race_dummies = race_dummies(:, 1:end-1); 

% 2. structural multicollinearity
% centering age reduces the correlation between Age and Age^2
mean_age = mean(sample_age);
centered_age = sample_age - mean_age;
age_sq_centered = centered_age.^2;

% 3. assemble the design matrix (X)
X = [sample_income, ...
     centered_age, ...
     age_sq_centered, ... 
     log(sample_hh_size), ...
     race_dummies];

colNames = {'Income', 'Age_Centered', 'Age_Sq_Centered', 'Log_HH_Size', 'Race_D1', 'Race_D2'};

% 4. calculate correlation matrix
corr_matrix = corr(X);
fprintf('--- Correlation Matrix ---\n');
disp(array2table(corr_matrix, 'VariableNames', colNames, 'RowNames', colNames));

% 5. calculate Variance Inflation Factor (VIF)
% a VIF > 5 indicates problematic multicollinearity, closer to 1 is better
vif_values = zeros(size(X, 2), 1);
for i = 1:size(X, 2)
    y_temp = X(:, i);
    X_temp = X;
    X_temp(:, i) = []; % remove the current variable to predict it using the others
    
    % fit linear model to find R^2 of one predictor against others
    mdl = fitlm(X_temp, y_temp);
    vif_values(i) = 1 / (1 - mdl.Rsquared.Ordinary); % vif formula
end

% 6. Display VIF Table
vif_table = table(colNames', vif_values, 'VariableNames', {'Predictor', 'VIF'});
fprintf('\n--- Variance Inflation Factor (VIF) Results ---\n');
disp(vif_table);

% 7. Visualization
figure;
heatmap(colNames, colNames, corr_matrix);
title('Predictor Correlation Heatmap (Centered)');
set(gcf, 'Color', 'w');
% ============================================================
% GLOBAL MONTE CARLO SENSITIVITY ANALYSIS & OAT INDICES
% Randomizing Income, Age, Household Size, and Race
% ============================================================


% 1. initalize fixed parameters
state          = 'Pennsylvania';      
filing_status  = 'married_joint';     
include_snap   = true;                
xlsx_path      = 'taxfoundation_state_2025.xlsx'; 

% Load state tax table once
df_state = load_state_tax_tables(xlsx_path, false); 

% -------------------------
% 2. MONTE CARLO DISTRIBUTIONS
% -------------------------
num_trials = 1000;
rng('default'); % seed for reproducibility

% A. income (Lognormal Distribution to simulate real-world wealth skew)
m = 66935.3; %mean
v = 5238.862^2;%variance
mu = log((m^2)/sqrt(v+m^2));
sigma = sqrt(log(v/(m^2)+1));
incomes = lognrnd(mu, sigma, num_trials, 1);

% B. Age (Uniform Distribution: ages 18 to 80)
ages = randi([18, 80], num_trials, 1);

% C. Household Size (Shifted Poisson Distribution b/c it matches census distribution: mean ~2.5)
hh_sizes = poissrnd(1.5, num_trials, 1) + 1;

% D. Race (Weighted Categorical Distribution based on rough US demographics)
race_rand = rand(num_trials, 1);
races = strings(num_trials, 1);
for i = 1:num_trials
    if race_rand(i) < 0.60
        races(i) = "White/Other";
    elseif race_rand(i) < 0.73
        races(i) = "African American";
    else
        races(i) = "Asian";
    end
end

% -------------------------
% 3. PREALLOCATE RESULT ARRAY
% -------------------------
mc_final_disposable = zeros(num_trials, 1);

% -------------------------
% 4. RUN SIMULATION LOOP
% -------------------------
fprintf('Running Global Monte Carlo simulation with %d trials...\n', num_trials);

for i = 1:num_trials
    
    % get dynamic expenditures for this specific trial's demographics
    expenditure_race = 0;
    if races(i) == "African American"
        expenditure_race = 47622;
    elseif races(i) == "Asian"
        expenditure_race = 73924;
    else
        expenditure_race = 61982;
    end
    % calculate continuous expenditure values
    expenditure_age = -13670 + 3275 * ages(i) - 31.9 * (ages(i)^2);
    expenditure_household_size = 40647 + 27346 * log(hh_sizes(i));
    expenditure_income = 27680 + 0.341 * incomes(i);
    % apply structural weights to find total estimated essential spending
    total_expenditure = 0.44591 * expenditure_income + ...
                        0.13727 * expenditure_race + ...
                        0.1892 * expenditure_age + ...
                        0.22762 * expenditure_household_size;
                        
    % run the core tax and SNAP model 
    res = tax_snap_and_disposable_summary( ...
        incomes(i), state, filing_status, hh_sizes(i), char(races(i)), ages(i), df_state, include_snap);
    
    % store the DI
    mc_final_disposable(i) = res.disposable_income - total_expenditure; 
end

fprintf('Simulation complete.\n\n');

% calculate % of population in debt (Negative Disposable Income)
in_debt_count = sum(mc_final_disposable < 0);
debt_percentage = (in_debt_count / num_trials) * 100;

% -------------------------
% 5. DISPLAY SUMMARY STATISTICS
% -------------------------
fprintf('--- POPULATION SUMMARY STATISTICS ---\n');
fprintf('Mean Final Disposable:   $%.2f\n', mean(mc_final_disposable));
fprintf('Median Final Disposable: $%.2f\n', median(mc_final_disposable));
fprintf('Population in Debt:      %.1f%%\n', debt_percentage);

% -------------------------
% 6. PLOT RESULTS 
% -------------------------
figure('Name', 'Monte Carlo Analysis: Final Output', 'Position', [100, 100, 1000, 450]);

% Subplot 1: The Macro View (Histogram)
subplot(1, 2, 1);
histogram(mc_final_disposable, 40, 'FaceColor', '#7E2F8E');
xline(0, 'r--', 'LineWidth', 2, 'Label', 'Debt Threshold');
title('Distribution of Final Disposable Income');
xlabel('Final Disposable Income ($)');
ylabel('Frequency (Simulated Individuals)');
grid on;

% Subplot 2: The Micro View (Grouped by Race)
subplot(1, 2, 2);
% gscatter(X, Y, Group, Colors, Symbol, Size)
gscatter(incomes, mc_final_disposable, races, ['#0072BD'; '#D95319'; '#EDB120'], '.', 12);
yline(0, 'r--', 'LineWidth', 2, 'HandleVisibility', 'off'); % Red debt line
title('Sensitivity: Gross Income vs. Final Disposable');
xlabel('Gross Income ($)');
ylabel('Final Disposable Income ($)');
legend('Location', 'best');
grid on;
% -------------------------
% 7. LOCAL SENSITIVITY INDICES (OAT)
% -------------------------
fprintf('\n--- LOCAL SENSITIVITY INDICES (OAT) ---\n');
% define a standard baseline persona
base_income = 75000;
base_age    = 40;
base_hh     = 3;
base_race   = 'White/Other';

% get baseline DI
base_disp = calculate_final_disposable_helper(base_income, state, filing_status, base_hh, base_race, base_age, df_state, include_snap);

% 1. income sensitivity (+10% shift)
inc_shift = 0.10;
disp_inc_up = calculate_final_disposable_helper(base_income * (1 + inc_shift), state, filing_status, base_hh, base_race, base_age, df_state, include_snap);
si_income = ((disp_inc_up - base_disp) / base_disp) / inc_shift;

% 2. age sensitivity (+10% shift)
age_shift = 0.10;
disp_age_up = calculate_final_disposable_helper(base_income, state, filing_status, base_hh, base_race, base_age * (1 + age_shift), df_state, include_snap);
si_age = ((disp_age_up - base_disp) / base_disp) / age_shift;

% 3. Household Size Sensitivity (+1 Person)
% Note: we add +1 person because a 10% shift of 3 people is 3.3 (which is impossible). 
% adding 1 person to a 3-person home is a 33.33% increase.
hh_shift_pct = 1 / base_hh; 
disp_hh_up = calculate_final_disposable_helper(base_income, state, filing_status, base_hh + 1, base_race, base_age, df_state, include_snap);
si_hh = ((disp_hh_up - base_disp) / base_disp) / hh_shift_pct;

fprintf('Sensitivity Index (SI) - Gross Income:   %.2f\n', si_income);
fprintf('Sensitivity Index (SI) - Age:           %.2f\n', si_age);
fprintf('Sensitivity Index (SI) - Household Size: %.2f\n', si_hh);


%% ============================================================
% WRAPPER FUNCTION FOR SENSITIVITY CALCULATIONS
% ============================================================
function final_disp = calculate_final_disposable_helper(income, state, filing, hh, race, age, df_state, snap_flag)
    res = tax_snap_and_disposable_summary(income, state, filing, hh, race, age, df_state, snap_flag);
    if strcmp(race, 'African American')
        exp_race = 47622;
    elseif strcmp(race, 'Asian')
        exp_race = 73924;
    else
        exp_race = 61982;
    end
    exp_age = -13670 + 3275 * age - 31.9 * (age^2);
    exp_hh  = 40647 + 27346 * log(max(1, hh));
    exp_inc = 27680 + 0.341 * income;
    
    tot_exp = (0.44591 * exp_inc) + (0.13727 * exp_race) + (0.18920 * exp_age) + (0.22762 * exp_hh);
    final_disp = res.disposable_income - tot_exp;
end


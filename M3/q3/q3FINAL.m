% ============================================================
% NEVADA GAMBLING SIMULATION & REHAB OPTIMIZATION W/ VORONOI
%
% Pipeline Overview:
%   1) loads Nevada county demographics (Age, Race, HH, Income).
%   2) generates N_SIM random individuals per county
%   3) uses the total county losses as weights in a K-Means clustering 
%      algorithm to optimally place 10 Rehabilitation Centers, visualized with Voronoi.
% =========================================================================

clear; clc;
rng(2026); % set seed for reproducibility

%% ============================================================
% 1. SIMULATION CONFIGURATION & DATA LOADING
% ============================================================
N_SIM = 1000;              % number of simulated people per county
filing_status = "married_joint";
include_snap  = true;
USE_TAX_TABLE = false;     % set true if taxfoundation_state_2025.xlsx is present (if state tax)

% ====================== LOAD DATA ============================

% load Census/Demographic Data (All_Data.csv)
fprintf('Loading All_Data.csv...\n');
opts = detectImportOptions("All_Data.csv", 'Delimiter', ',');
opts.VariableNamingRule = 'preserve';
counties_all = readtable("All_Data.csv", opts);

% load Education Data
fprintf('Loading EducationReport.xlsx...\n');
edu_tbl = readtable("EducationReport.xlsx", 'ReadVariableNames', false);
edu_tbl.Properties.VariableNames = {'State', 'BachelorsPlusFrac'};

% tax table
T_tax = [];
if USE_TAX_TABLE
    fprintf('Loading taxfoundation_state_2025.xlsx...\n');
    T_tax = readtable("taxfoundation_state_2025.xlsx", "Sheet", "Sheet1", "PreserveVariableNames", true);
end

% filter the national dataset down to just Nevada counties
nv_mask = strcmp(strtrim(string(counties_all.State)), "Nevada");
nv_counties = counties_all(nv_mask, :);
n_counties = height(nv_counties);
fprintf('Found %d Nevada counties.\n\n', n_counties);

% get Nevada bachelor's degree+ probability (used for Q2 demographic multipliers)
nv_edu_mask = strcmpi(string(edu_tbl.State), "Nevada");
if any(nv_edu_mask)
    P_BACHELORS = edu_tbl.BachelorsPlusFrac(find(nv_edu_mask, 1));
else
    P_BACHELORS = 0.274;  % fallback
    fprintf('Warning: Nevada not found in EducationReport. Using default %.1f%%.\n', P_BACHELORS*100);
end
fprintf('Nevada bachelor''s degree+ probability: %.1f%%\n\n', P_BACHELORS*100);

%% ============================================================
% 2. DEFINE DEMOGRAPHIC BINS & MARKOV BASE RATES
% ============================================================
% age bins: column headers in All_Data.csv are Age 22, 27, ..., 90.
% these represent population counts in age bins centered on those values
age_bins = [22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 72, 77, 82, 90];
age_col_names = strcat("Age ", string(age_bins));

% household size bins
hh_sizes = [1, 2, 3, 4];
hh_col_names = ["1 person household", "2 person household", ...
                "3 person household", "4 person household"];

% Q2 Markov Chain Base Annual Transition Rates
ANNUAL_BASE.non_to_casual         = 0.04;
ANNUAL_BASE.casual_to_non         = 0.15;
ANNUAL_BASE.casual_to_problem     = 0.02;
ANNUAL_BASE.problem_to_recovered  = 0.25;
ANNUAL_BASE.recovered_to_problem  = 0.25;

%% ============================================================
% 3. MAIN MONTE CARLO SIMULATION LOOP (COUNTY BY COUNTY)
% ============================================================
fprintf('%s\n', repmat('=', 1, 70));
fprintf('NEVADA COUNTY GAMBLING LOSS SIMULATION\n');
fprintf('  Simulating %d people per county across %d counties\n', N_SIM, n_counties);
fprintf('%s\n\n', repmat('=', 1, 70));

% pre-allocate output
county_name_out    = strings(n_counties, 1);
population_out     = zeros(n_counties, 1);
avg_disp_income    = zeros(n_counties, 1);
avg_net_gambling   = zeros(n_counties, 1);
total_county_loss  = zeros(n_counties, 1);
pct_active_gambler = zeros(n_counties, 1);

for ci = 1:n_counties

    row = nv_counties(ci, :);
    county_name = string(row.("Geographic Area Name"){1});
    state_name  = "Nevada";
    pop_18plus  = row.("Population above 18");
    income      = row.("Median Income");

    % extract race probabilites 
    pop_white = row.White;
    pop_black = row.Black;
    pop_asian = row.Asian;

    % extract age distribution
    age_counts = zeros(1, length(age_bins));
    for ai = 1:length(age_bins)
        age_counts(ai) = row.(age_col_names{ai});
    end
    age_probs = age_counts / sum(age_counts);

    % extract household size distribution
    hh_counts = zeros(1, 4);
    for hi = 1:4
        hh_counts(hi) = row.(hh_col_names{hi});
    end
    hh_probs = hh_counts / sum(hh_counts);

    % race weights for expenditure
    pop_race_total = pop_white + pop_black + pop_asian;
    if pop_race_total == 0
        w_white = 1.0; w_black = 0.0; w_asian = 0.0;
    else
        w_white = pop_white / pop_race_total;
        w_black = pop_black / pop_race_total;
        w_asian = pop_asian / pop_race_total;
    end

    %simulate N_SIM people
    person_disp       = zeros(N_SIM, 1);
    person_net_gamble = zeros(N_SIM, 1);
    person_is_gambler = zeros(N_SIM, 1);

    for pi = 1:N_SIM

        % randomly sample age from county age distribution
        sampled_age = age_bins(weighted_choice(1:length(age_bins), age_probs));

        % randomly sample household size
        sampled_hh = hh_sizes(weighted_choice(1:4, hh_probs));

        % randomly sample gender (50/50)
        if rand() < 0.5
            gender = 'male';
        else
            gender = 'female';
        end

        % randomly sample education
        if rand() < P_BACHELORS
            education = 'bachelors_plus';
        else
            education = 'no_college';
        end

        % randomly sample race for expenditure (individual-level)
        race_roll = rand();
        if race_roll < w_black
            race_exp = expenditure_race_component("African American");
        elseif race_roll < w_black + w_asian
            race_exp = expenditure_race_component("Asian");
        else
            race_exp = expenditure_race_component("White/Other");
        end

     % =========================================================
        % 3b. Q1 MODULE: Compute True Disposable Income
        % =========================================================

        fed_tax = federal_income_tax_2025(income, filing_status);

        % State tax (Nevada has no state income tax)
        if USE_TAX_TABLE && ~isempty(T_tax)
            try
                taxes = total_us_income_tax_2025(income, state_name, filing_status, T_tax);
                state_tax_val = taxes.state;
            catch
                state_tax_val = 0.0;  % Nevada: no income tax
            end
        else
            state_tax_val = 0.0;  % Nevada: no state income tax
        end

        total_tax = fed_tax + state_tax_val;

        % SNAP
        snap_monthly_val = 0.0;
        if include_snap
            snap_out = snap_monthly_benefit_fy26_48dc(income, sampled_hh, true, true);
            snap_monthly_val = snap_out.benefit_monthly;
        end
        snap_annual_val = snap_monthly_val * 12.0;

        % Disposable income before expenditure
        disp_before = double(income) - total_tax + snap_annual_val;

        % Expenditure (using individual race, age, household size)
        [total_exp, ~] = expenditure_model_mixed( ...
            double(income), race_exp, double(sampled_age), double(sampled_hh));

        % Disposable after necessary expenditure
        disp_after = disp_before - total_exp;
        person_disp(pi) = disp_after;

        % =========================================================
        % 3c. Q2 MODULE: Run Markov Chain Gambling Simulation
        % =========================================================
        % Map exact age to broader Q2 Markov multipliers
        if sampled_age < 35
            age_group = '18-34';
        elseif sampled_age < 50
            age_group = '35-49';
        elseif sampled_age < 65
            age_group = '50-64';
        else
            age_group = '65+';
        end

        % floor disposable income at 0 (people in debt wager minimums, not negative $)
        gambling_income = max(disp_after, 0);
        % run 365 days of simulated bets and transitions
        result = simulate_person(gender, age_group, education, ...
                                 gambling_income, pi + ci*10000, 365, ANNUAL_BASE);

        person_net_gamble(pi) = result.annual_net;
        person_is_gambler(pi) = result.days_gambling > 0;

    end  % end person loop

    % County Summary
    county_name_out(ci)    = county_name;
    population_out(ci)     = pop_18plus;
    avg_disp_income(ci)    = mean(person_disp);
    avg_net_gambling(ci)   = mean(person_net_gamble);
    total_county_loss(ci)  = mean(person_net_gamble) * double(pop_18plus);
    pct_active_gambler(ci) = mean(person_is_gambler) * 100;

    fprintf('  %-25s | Pop: %8d | Avg Disp: $%8.0f | Avg Gamble Net: $%7.0f | Total: $%12.0f | Active: %.1f%%\n', ...
        county_name, pop_18plus, avg_disp_income(ci), avg_net_gambling(ci), ...
        total_county_loss(ci), pct_active_gambler(ci));

end  % end county loop

% ====================== BUILD RESULTS TABLE ====================
Results = table( ...
    county_name_out, population_out, avg_disp_income, ...
    avg_net_gambling, total_county_loss, pct_active_gambler, ...
    'VariableNames', { ...
        'County', 'Adult_Population', 'Avg_Disposable_After_Expenditure', ...
        'Avg_Gambling_Net_Per_Person', 'Total_County_Gambling_Loss', ...
        'Pct_Active_Gamblers'});

% ====================== SAVE OUTPUT ============================
out_csv = "Nevada_County_Gambling_Results.csv";
writetable(Results, out_csv);
fprintf('\nResults saved to: %s\n', out_csv);

% ====================== SUMMARY ================================
fprintf('\n%s\n', repmat('=', 1, 70));
fprintf('NEVADA STATEWIDE SUMMARY\n');
fprintf('%s\n', repmat('=', 1, 70));
total_pop = sum(population_out);
total_loss = sum(total_county_loss);
fprintf('  Total adult population:          %,d\n', total_pop);
fprintf('  Total estimated gambling loss:   $%,.0f\n', total_loss);
fprintf('  Avg gambling loss per adult:     $%.2f\n', total_loss / total_pop);
fprintf('  Avg %% active gamblers:           %.1f%%\n', mean(pct_active_gambler));
[~, worst_idx] = min(total_county_loss);
[~, best_idx]  = max(total_county_loss);
fprintf('  Largest total loss:  %s ($%,.0f)\n', county_name_out(best_idx), total_county_loss(best_idx));
fprintf('  Smallest total loss: %s ($%,.0f)\n', county_name_out(worst_idx), total_county_loss(worst_idx));
fprintf('%s\n', repmat('=', 1, 70));

% ========================= FUNCTIONS =========================

% weighted random choice using Empirical CDF
% selects an index from 'values' proportional to the provided 'probs'
function choice = weighted_choice(values, probs)
    probs = probs / sum(probs);
    cdf = cumsum(probs);
    r = rand();
    idx = find(cdf >= r, 1, 'first');
    if isempty(idx)
        idx = length(values);
    end
    choice = values(idx);
end

% ============================================================
% Q1 FUNCTIONS: Disposable Income Calculation
% ============================================================

% race expenditure component lookup 
function val = expenditure_race_component(race)
    r = lower(strtrim(char(string(race))));
    if strcmp(r, "african american") || strcmp(r, "black")
        val = 47622;
    elseif strcmp(r, "asian")
        val = 73924;
    elseif strcmp(r, "white/other") || strcmp(r, "white") || strcmp(r, "other")
        val = 61982;
    else
        val = 61982;
    end
end

% ----- Expenditure model (accepts pre-computed race component) -----
function [total_expenditure, breakdown] = expenditure_model_mixed( ...
        income, mixed_race_exp, age, household_size)

    A  = double(age);
    HS = double(household_size);
    I  = double(income);

    expenditure_age            = -13670 + 3275*A - 31.9*A*A; %quadratic
    expenditure_household_size = 40647 + 27346*log(HS); %logarithmic 
    expenditure_income         = 27680 + 0.341*I; % linear
    % calculate weighted total using derived component weights
    total_expenditure = 0.44591 * expenditure_income   + ...
                        0.13727 * mixed_race_exp        + ...
                        0.1892  * expenditure_age       + ...
                        0.22762 * expenditure_household_size;

    breakdown = struct();
    breakdown.expenditure_income         = expenditure_income;
    breakdown.expenditure_race_mixed     = mixed_race_exp;
    breakdown.expenditure_age            = expenditure_age;
    breakdown.expenditure_household_size = expenditure_household_size;
end

% Tax and SNAP logic blocks are identical to Q1 model, comments omitted for
% brevity
function out = total_us_income_tax_2025(gross_income, state, filing_status, T)
    fed = federal_income_tax_2025(gross_income, filing_status);
    st  = state_income_tax_2025(gross_income, state, filing_status, T);
    out = struct();
    out.federal = double(fed);
    out.state   = double(st);
    out.total   = double(fed + st);
end

% ----- Federal income tax (TY2025) -----
function tax = federal_income_tax_2025(gross_income, filing_status)
    [brackets, std_ded] = federal_tables_2025(filing_status);
    taxable = max(0.0, double(gross_income) - double(std_ded));
    tax = tax_from_brackets(taxable, brackets);
end

function [brackets, std_ded] = federal_tables_2025(filing_status)
    fs = lower(strtrim(char(string(filing_status))));
    switch fs
        case 'single'
            brackets = [11925 0.10; 48475 0.12; 103350 0.22; 197300 0.24; ...
                        250525 0.32; 626350 0.35; Inf 0.37];
            std_ded = 15750;
        case 'married_joint'
            brackets = [23850 0.10; 96950 0.12; 206700 0.22; 394600 0.24; ...
                        501050 0.32; 751600 0.35; Inf 0.37];
            std_ded = 31500;
        case 'married_separate'
            brackets = [11925 0.10; 48475 0.12; 103350 0.22; 197300 0.24; ...
                        250525 0.32; 375800 0.35; Inf 0.37];
            std_ded = 15750;
        case 'head'
            brackets = [17000 0.10; 64850 0.12; 103350 0.22; 197300 0.24; ...
                        250500 0.32; 626350 0.35; Inf 0.37];
            std_ded = 23625;
        otherwise
            error("Unknown filing_status: %s", fs);
    end
end

function tax = tax_from_brackets(taxable_income, brackets)
    if taxable_income <= 0, tax = 0.0; return; end
    tax = 0.0;
    prev_top = 0.0;
    for i = 1:size(brackets,1)
        top  = brackets(i,1);
        rate = brackets(i,2);
        if isinf(top)
            tax = tax + (taxable_income - prev_top) * rate;
            break;
        end
        if taxable_income > top
            tax = tax + (top - prev_top) * rate;
            prev_top = top;
        else
            tax = tax + (taxable_income - prev_top) * rate;
            break;
        end
    end
    tax = max(0.0, tax);
end

% ----- State income tax -----
function tax = state_income_tax_2025(gross_income, state, filing_status, T)
    mustHave = ["State","Rates","Brackets","Rates_1","Brackets_1"];
    have = string(T.Properties.VariableNames);
    for k = 1:numel(mustHave)
        if ~ismember(mustHave(k), have)
            error("Missing column '%s'.", mustHave(k));
        end
    end

    fs = lower(strtrim(char(string(filing_status))));
    use_mfj = ismember(fs, {'married_joint','married filing jointly','mfj'});
    if use_mfj
        rateCol = "Rates_1"; topCol = "Brackets_1";
    else
        rateCol = "Rates"; topCol = "Brackets";
    end

    target = normalize_input_state(state);

    start_row = NaN;
    for r = 1:height(T)
        v = T.State{r};
        if isBlankCell(v), continue; end
        if strcmp(normalize_sheet_state_label(v), target)
            start_row = r; break;
        end
    end
    if isnan(start_row)
        error("State '%s' not found in tax table.", char(string(state)));
    end

    end_row = height(T);
    for r = start_row+1:height(T)
        v = T.State{r};
        if ~isBlankCell(v), end_row = r-1; break; end
    end

    rates_raw = T.(rateCol)(start_row:end_row);
    tops_raw  = T.(topCol)(start_row:end_row);

    rates = double(rates_raw(~isnan(rates_raw)))';
    if isempty(rates), tax = 0.0; return; end

    tops = double(tops_raw(~isnan(tops_raw)))';
    tops = unique(tops, 'stable');

    if numel(rates) == 1
        tax = double(gross_income) * rates(1); return;
    end

    n_brackets = min(numel(tops), numel(rates)-1);
    if n_brackets <= 0, error("Could not align brackets."); end

    brackets = zeros(n_brackets+1, 2);
    for i = 1:n_brackets
        brackets(i,:) = [tops(i), rates(i)];
    end
    brackets(n_brackets+1,:) = [Inf, rates(n_brackets+1)];

    tax = tax_from_brackets(double(gross_income), brackets);
end

function key = normalize_sheet_state_label(x)
    s = lower(strtrim(char(string(x))));
    s = regexprep(s, '\s*\(.*\)\s*$', '');
    s = strrep(s, '.', '');
    s = regexprep(s, '\s+', ' ');
    key = strtrim(s);
end

function key = normalize_input_state(state)
    raw = lower(strtrim(char(string(state))));
    switch raw
        case {"nevada", "nev"}, mapped = "Nev.";
        otherwise, mapped = string(state);
    end
    key = normalize_sheet_state_label(mapped);
end

function tf = isBlankCell(x)
    if isempty(x), tf = true; return; end
    if ischar(x),   tf = isempty(strtrim(x)); return; end
    if isstring(x), tf = (isscalar(x) && (ismissing(x) || strlength(strtrim(x))==0)); return; end
    tf = false;
end

% ----- SNAP (FY2026 simplified) -----
function out = snap_monthly_benefit_fy26_48dc(annual_gross_income, household_size, use_gross_test, use_net_test)
    MAX_BASE   = [298 546 785 994 1183 1421 1571 1789];
    MAX_ADDL   = 218;
    GROSS_BASE = [1696 2292 2888 3483 4079 4675 5271 5867];
    GROSS_ADDL = 596;
    NET_BASE   = [1305 1763 2221 2680 3138 3596 4055 4513];
    NET_ADDL   = 459;
    MIN_ALLOT  = 24;

    hh = double(household_size);
    gross_monthly = double(annual_gross_income) / 12.0;

    gross_limit = snap_lookup(hh, GROSS_BASE, GROSS_ADDL);
    net_limit   = snap_lookup(hh, NET_BASE,   NET_ADDL);
    std_ded     = snap_standard_deduction(hh);
    est_net     = max(0.0, gross_monthly - double(std_ded));

    eligible = true;
    if use_gross_test && gross_monthly > gross_limit, eligible = false; end
    if use_net_test   && est_net       > net_limit,   eligible = false; end

    max_allot = snap_lookup(hh, MAX_BASE, MAX_ADDL);

    if ~eligible
        out = struct("eligible",0,"gross_monthly",gross_monthly,"est_net_monthly",est_net, ...
                     "max_allotment",double(max_allot),"benefit_monthly",0.0);
        return;
    end

    benefit = floor(double(max_allot) - 0.30 * est_net);
    if hh <= 2 && benefit > 0 && benefit < MIN_ALLOT, benefit = MIN_ALLOT; end
    benefit = max(0.0, double(benefit));

    out = struct("eligible",1,"gross_monthly",gross_monthly,"est_net_monthly",est_net, ...
                 "max_allotment",double(max_allot),"benefit_monthly",benefit);
end

function std_ded = snap_standard_deduction(hh)
    if hh <= 3, std_ded = 209;
    elseif hh == 4, std_ded = 223;
    elseif hh == 5, std_ded = 261;
    else, std_ded = 299;
    end
end

function val = snap_lookup(hh, base_vec, addl)
    if hh <= 0, val = 0;
    elseif hh <= 8, val = base_vec(hh);
    else, val = base_vec(8) + (hh-8)*addl;
    end
end


% ============================================================
% Q2 FUNCTIONS: Markov Chain Gambling Simulation
% ============================================================

% returns multiplicative modifiers for transition probabilities based on demographics
function mults = get_demographic_mults()
    mults.gender.male.non_to_casual        = 2.0;
    mults.gender.male.casual_to_problem    = 1.8;
    mults.gender.male.problem_to_recovered = 0.85;
    mults.gender.female = struct();
    mults.age.x18_34.non_to_casual        = 35/22;
    mults.age.x18_34.casual_to_problem    = 1.4;
    mults.age.x18_34.problem_to_recovered = 0.9;
    mults.age.x35_49.non_to_casual        = 34/22;
    mults.age.x35_49.casual_to_problem    = 1.0;
    mults.age.x35_49.problem_to_recovered = 1.1;
    mults.age.x50_64.non_to_casual        = 10/22;
    mults.age.x50_64.casual_to_problem    = 0.7;
    mults.age.x50_64.problem_to_recovered = 1.2;
    mults.age.x65_plus.non_to_casual        = 4/22;
    mults.age.x65_plus.casual_to_problem    = 0.5;
    mults.age.x65_plus.problem_to_recovered = 1.3;
    mults.education.no_college.casual_to_problem    = 1.3;
    mults.education.no_college.problem_to_recovered = 0.85;
    mults.education.bachelors_plus.casual_to_problem    = 0.75;
    mults.education.bachelors_plus.problem_to_recovered = 1.15;
end

function age_field = age_to_field(age_group)
    switch age_group
        case '18-34',  age_field = 'x18_34';
        case '35-49',  age_field = 'x35_49';
        case '50-64',  age_field = 'x50_64';
        case '65+',    age_field = 'x65_plus';
        otherwise,     age_field = 'x18_34';
    end
end

function val = getfield_default(s, field, default)
    if isfield(s, field)
        val = s.(field);
    else
        val = default;
    end
end

function combined = get_combined_multipliers(gender, age_group, education)
    DM = get_demographic_mults();
    fields_to_combine = {'non_to_casual', 'casual_to_non', 'casual_to_problem', ...
                         'problem_to_recovered', 'recovered_to_problem'};
    combined = struct();
    for fi = 1:length(fields_to_combine)
        combined.(fields_to_combine{fi}) = 1.0;
    end
    if isfield(DM.gender, gender)
        gender_mults = DM.gender.(gender);
        fnames = fieldnames(gender_mults);
        for fi = 1:length(fnames)
            combined.(fnames{fi}) = combined.(fnames{fi}) * gender_mults.(fnames{fi});
        end
    end
    age_field = age_to_field(age_group);
    if isfield(DM.age, age_field)
        age_mults = DM.age.(age_field);
        fnames = fieldnames(age_mults);
        for fi = 1:length(fnames)
            combined.(fnames{fi}) = combined.(fnames{fi}) * age_mults.(fnames{fi});
        end
    end
    if isfield(DM.education, education)
        edu_mults = DM.education.(education);
        fnames = fieldnames(edu_mults);
        for fi = 1:length(fnames)
            combined.(fnames{fi}) = combined.(fnames{fi}) * edu_mults.(fnames{fi});
        end
    end
end
% applies multipliers and bounds probabilities [0, 0.99]
function adjusted = get_adjusted_rates(gender, age_group, education, ANNUAL_BASE)
    mults = get_combined_multipliers(gender, age_group, education);
    fnames = fieldnames(ANNUAL_BASE);
    adjusted = struct();
    for fi = 1:length(fnames)
        key = fnames{fi};
        mult_val = getfield_default(mults, key, 1.0);
        adjusted.(key) = min(ANNUAL_BASE.(key) * mult_val, 0.99);
    end
end

% converts annual probability to a daily probability assuming independence
function p_daily = to_daily(p_annual)
    p_daily = 1.0 - (1.0 - p_annual)^(1.0 / 365.0);
end
% builds 4x4 Markov Transition Matrix (State 1: Non, 2: Casual, 3: Problem, 4: Recovered)
function T = build_transition_matrix(annual_rates)
    n_c = to_daily(getfield_default(annual_rates, 'non_to_casual', 0));
    c_n = to_daily(getfield_default(annual_rates, 'casual_to_non', 0));
    c_p = to_daily(getfield_default(annual_rates, 'casual_to_problem', 0));
    p_r = to_daily(getfield_default(annual_rates, 'problem_to_recovered', 0));
    r_p = to_daily(getfield_default(annual_rates, 'recovered_to_problem', 0));
    T = zeros(4, 4);
    T(1, :) = [1 - n_c, n_c, 0, 0];
    c_s = max(0, 1 - c_n - c_p);
    T(2, :) = [c_n, c_s, c_p, 0];
    p_s = max(0, 1 - p_r);
    T(3, :) = [0, 0, p_s, p_r];
    r_s = max(0, 1 - r_p);
    T(4, :) = [0, 0, r_p, r_s];
end

% dictates starting state of the user based on demographics
function dist = initial_state_dist(gender, age_group)
    key = [gender '_' strrep(strrep(age_group, '-', '_'), '+', 'plus')];
    switch key
        case 'male_18_34',    casual_frac = 0.50;
        case 'male_35_49',    casual_frac = 0.48;
        case 'male_50_64',    casual_frac = 0.18;
        case 'male_65plus',   casual_frac = 0.07;
        case 'female_18_34',  casual_frac = 0.22;
        case 'female_35_49',  casual_frac = 0.21;
        case 'female_50_64',  casual_frac = 0.05;
        case 'female_65plus', casual_frac = 0.02;
        otherwise,            casual_frac = 0.22;
    end
    if strcmp(gender, 'male')
        gender_mult = 2.0;
    else
        gender_mult = 1.0;
    end
    if ismember(age_group, {'18-34', '35-49'})
        age_mult = 1.4;
    else
        age_mult = 0.6;
    end
    problem_frac = 0.02 * gender_mult * age_mult;
    problem_frac = min(problem_frac, casual_frac * 0.15);
    recovered_frac = 0.02;
    non_frac = max(0, 1.0 - casual_frac - problem_frac - recovered_frac);
    dist = [non_frac, casual_frac, problem_frac, recovered_frac];
end

% aplies seasonal downturn for casual gamblers during the off-peak sports season (Summer)
function peak = is_sports_peak(day_of_year)
    peak = ~(day_of_year >= 182 && day_of_year <= 212);
end
% randomly sizes the daily wager as a fraction of disposable income (Lognormal)
function frac = sample_wager_fraction(state)
    switch state
        case 1, frac = 0.0; return;
        case 2, mean_f = 0.016; cv = 0.80; %casual
        case 3, mean_f = 0.043; cv = 1.00; %problem
        case 4, frac = 0.0; return;
        otherwise, frac = 0.0; return;
    end
    sigma2 = log(1 + cv^2);
    mu = log(mean_f) - sigma2 / 2;
    frac = exp(mu + sqrt(sigma2) * randn());
    frac = min(frac, 0.60); % cap single day wager at 60% of monthly income
end
% problem gamblers exhibit loss-chasing by placing many more bets per session
function n_bets = sample_bets_per_session(state)
    if state == 2
        n_bets = randi([1, 3]); % casual: 1-3 bets
    elseif state == 3
        PROBLEM_BETS_MU    = 1.39;
        PROBLEM_BETS_SIGMA = 0.60;
        n = exp(PROBLEM_BETS_MU + PROBLEM_BETS_SIGMA * randn());
        n_bets = round(min(max(n, 1), 30)); % problem: Lognormal up to 30 bets
    else
        n_bets = 0;
    end
end
% resolves a day's gambling session against the house edge
function outcome = daily_net_outcome(state, monthly_disposable_income, day_of_year)
    HOUSE_EDGE = 0.10; % baseline 10%
    SEASON_MULTIPLIER_CASUAL = 0.4;
    switch state
        case 1, base_freq = 0.000;
        case 2, base_freq = 0.142;
        case 3, base_freq = 0.714;
        case 4, base_freq = 0.000;
        otherwise, base_freq = 0.000;
    end
    if base_freq == 0
        outcome = 0.0;
        return;
    end
    if state == 2 && ~is_sports_peak(day_of_year)
        base_freq = base_freq * SEASON_MULTIPLIER_CASUAL;
    end
    if rand() > base_freq % did not gamble today
        outcome = 0.0;
        return;
    end
    frac = sample_wager_fraction(state);
    session_wager = frac * monthly_disposable_income;
    n_bets = sample_bets_per_session(state);
    if n_bets == 0
        outcome = 0.0;
        return;
    end
    win_prob = 0.5 - HOUSE_EDGE / 2;
    if state == 3
        win_prob = 0.5 - 0.15 / 2;% problem gamblers often take worse odds (e.g. parlays)
    end
    per_bet = session_wager / n_bets;
    wins = rand(1, n_bets) < win_prob;
    outcomes = zeros(1, n_bets);
    outcomes(wins)  =  per_bet;
    outcomes(~wins) = -per_bet;
    outcome = sum(outcomes);
end

% top-level function: walks a user through 365 days of Markov state changes and betsfunction result = simulate_person(gender, age_group, education, ...
function result = simulate_person(gender, age_group, education, ...
                                   annual_disposable_income, seed, n_days, ANNUAL_BASE)
    ENTERTAINMENT_BUDGET_FRACTION = 0.046;
    if nargin < 6 || isempty(n_days)
        n_days = 365;
    end
    rng(seed);
    monthly_income = annual_disposable_income / 12.0;
    adj_rates = get_adjusted_rates(gender, age_group, education, ANNUAL_BASE);
    T = build_transition_matrix(adj_rates);
    entertainment_budget = annual_disposable_income * ENTERTAINMENT_BUDGET_FRACTION;
    init_probs = initial_state_dist(gender, age_group);
    state = weighted_choice(1:4, init_probs);
    states = zeros(1, n_days);
    daily_outcomes = zeros(1, n_days);
    cumulative_loss = 0.0;
    for day = 1:n_days
        states(day) = state;
        daily_outcomes(day) = daily_net_outcome(state, monthly_income, mod(day - 1, 365) + 1);
        cumulative_loss = cumulative_loss + daily_outcomes(day);
        % check for casual gambler budget exhaustion (stop-loss logic)
        if state == 2 && cumulative_loss < -entertainment_budget
            state = 1;% forced to stop gambling
        else
            state = weighted_choice(1:4, T(state, :)); % advance Markov State
        end
    end
    result.states          = states;
    result.daily_outcomes  = daily_outcomes;
    result.annual_net      = sum(daily_outcomes);
    result.days_gambling   = sum(daily_outcomes ~= 0);
    result.days_casual     = sum(states == 2);
    result.days_problem    = sum(states == 3);
    result.days_recovered  = sum(states == 4);
    result.pct_income_net  = 0;
    if annual_disposable_income > 0
        result.pct_income_net = (sum(daily_outcomes) / annual_disposable_income) * 100;
    end
    result.budget_exceeded = cumulative_loss < -entertainment_budget;
end

%% ============================================================
% PART 4: Q3 NEVADA REHABILITATION CENTER OPTIMIZATION
% Places 10 rehabilitation centers using weighted k-means clustering 
% on county gambling losses, visualized with Voronoi tessellation.
% ============================================================

% Nevada County Coordinates and Loss Estimates 
county_names = {'Carson City','Churchill County','Clark County','Douglas County',...
    'Elko County','Esmeralda County','Eureka County','Humboldt County',...
    'Lander County','Lincoln County','Lyon County','Mineral County',...
    'Nye County','Pershing County','Storey County','Washoe County','White Pine County'};

county_lon = [-119.767, -118.344, -115.118, -119.618, -115.352, -117.634, ...
              -116.005, -118.148, -117.032, -114.887, -119.168, -118.399, ...
              -116.884, -118.396, -119.527, -119.641, -114.898];

county_lat = [39.164, 39.549, 36.215, 38.912, 41.142, 37.786, ...
              39.977, 41.409, 39.882, 37.659, 38.864, 38.514, ...
              38.050, 40.456, 39.389, 40.654, 39.426];

est_loss = [8565589, 4153481, 373759436, 10385300, 9561424, 41259, ...
            224893, 3059932, 1087186, 696844, 10976930, 581380, ...
            7511417, 934401, 945291, 92723314, 1627607];

%% Outer Boundary Polygon Coordinates for Nevada
boundary_lon = [-114.046555 -114.047134 -114.047728 -114.049893 -114.050154 -114.049862 -114.049834 -114.050091 -114.050120 -114.049903 -114.050423 -114.048473 -114.051109 -114.051670 -114.051785 -114.051728 -114.052472 -114.052689 -114.052718 -114.052685 -114.052701 -114.051927 -114.051927 -114.051800 -114.051800 -114.051974 -114.051974 -114.051822 -114.051749 -114.050600 -114.050583 -114.050578 -114.050562 -114.046488 -114.046403 -114.048515 -114.047106 -114.046838 -114.060302 -114.063021 -114.120193 -114.125796 -114.138202 -114.148774 -114.154130 -114.213690 -114.233289 -114.238799 -114.252651 -114.263146 -114.292663 -114.303614 -114.307235 -114.310857 -114.328777 -114.365835 -114.381446 -114.513256 -114.572031 -114.631716 -114.736165 -114.744857 -114.755618 -114.743576 -114.731296 -114.706130 -114.704211 -114.705611 -114.707710 -114.700308 -114.689407 -114.676707 -114.657506 -114.653406 -114.653806 -114.671147 -114.674981 -114.676733 -114.677643 -114.662125 -114.652005 -114.627137 -114.604314 -114.595931 -114.569238 -114.569569 -114.572747 -114.578524 -114.584300 -114.599120 -114.621956 -114.635469 -114.633544 -114.633013 -114.804249 -114.805030 -114.925381 -114.925480 -115.145813 -115.146788 -115.160068 -115.160599 -115.225273 -115.271342 -115.303743 -115.388866 -115.391535 -115.393996 -115.404537 -115.406079 -115.647202 -115.647683 -115.648029 -115.689302 -115.846080 -115.892975 -115.912858 -116.093601 -116.097216 -116.488233 -117.000895 -117.166187 -117.500909 -117.832726 -118.039849 -118.039798 -118.428581 -118.746598 -119.125982 -119.156863 -119.328498 -119.450623 -119.450612 -119.494022 -119.494183 -119.585437 -119.587066 -119.587679 -119.904315 -120.001014 -120.002461 -120.003402 -120.004504 -120.005746 -120.005743 -120.005414 -120.005413 -120.005320 -120.005318 -120.003117 -120.003116 -120.001319 -120.001319 -120.000502 -120.000607 -119.997291 -119.997175 -119.997234 -119.997124 -119.996183 -119.996182 -119.996155 -119.996155 -119.995926 -119.999231 -119.999232 -119.999358 -119.999866 -119.999168 -119.986678 -119.790087 -119.360177 -119.324182 -118.777228 -118.775869 -118.197189 -117.026222 -117.018294 -116.626770 -116.586937 -116.510452 -116.485823 -116.483094 -116.463528 -116.163931 -116.160833 -116.038602 -116.038570 -116.030754 -116.030758 -116.018960 -116.018945 -116.012219 -116.012212 -115.986880 -115.038256 -115.031783 -114.914187 -114.763825 -114.598267 -114.498259 -114.498243 -114.281854 -114.107428 -114.107259 -114.061763 -114.061774 -114.048257 -114.048246 -114.041723 -114.041107 -114.041152 -114.039882 -114.042145 -114.043803 -114.043831 -114.043505 -114.045281 -114.045577 -114.045518 -114.046555];

boundary_lat = [40.116931 39.906037 39.542742 38.677365 38.572920 38.547764 38.543784 38.404673 38.404536 38.148601 37.999961 37.809861 37.756276 37.746958 37.746249 37.745997 37.604776 37.517859 37.517264 37.502513 37.492014 37.370734 37.370459 37.293548 37.293044 37.284511 37.283848 37.090976 37.088434 37.000396 36.843141 36.800173 36.656259 36.473449 36.371873 36.289598 36.250591 36.194069 36.189363 36.186942 36.102228 36.077531 36.041284 36.027310 36.023862 36.015613 36.014289 36.014561 36.020193 36.025937 36.051118 36.066456 36.076544 36.083787 36.105501 36.133722 36.141665 36.151217 36.151610 36.142306 36.104367 36.098693 36.087166 35.983721 35.945157 35.878712 35.851984 35.848884 35.811885 35.700387 35.651412 35.640989 35.618289 35.610789 35.599490 35.520641 35.510564 35.499063 35.489742 35.444241 35.429165 35.409504 35.353584 35.325234 35.183480 35.163053 35.138725 35.128750 35.124999 35.121050 35.094678 35.028266 35.015644 35.002085 35.139689 35.140284 35.237039 35.237054 35.413182 35.413662 35.424129 35.424313 35.475907 35.512660 35.538207 35.605171 35.607271 35.609344 35.617605 35.618613 35.808995 35.809358 35.809629 35.842003 35.963596 35.999967 36.015359 36.155805 36.158346 36.459097 36.847694 36.970862 37.220282 37.464929 37.615245 37.615273 37.895613 38.124926 38.393170 38.414743 38.534648 38.619965 38.619964 38.649734 38.649852 38.713212 38.714345 38.714734 38.933324 38.999574 39.067489 39.112687 39.165599 39.225210 39.228664 39.313345 39.313848 39.316350 39.316479 39.445045 39.445113 39.722416 39.722420 39.779956 39.780779 40.071803 40.077245 40.091591 40.126363 40.262461 40.263532 40.321250 40.321838 40.499901 40.865899 40.867454 40.873101 41.183974 41.994540 41.995842 41.997544 41.994384 41.994278 41.992671 41.992692 41.996995 42.000252 41.999358 41.997750 41.997370 41.997096 41.996861 41.996885 41.996547 41.997555 41.997508 41.997460 41.997413 41.997399 41.997383 41.997762 41.997722 41.998048 41.998035 41.998534 41.996025 41.996008 41.999909 41.999909 41.994511 41.994599 41.994636 41.994264 41.993965 41.993831 41.993939 41.993797 41.993814 41.993721 41.993720 41.850573 41.850595 41.741991 40.999926 40.759205 40.758666 40.726292 40.506586 40.495801 40.494474 40.116931];

%% Weighted K-Means to Find 10 Optimal Centers
% we construct a synthetic cloud of 30,000 points scattered around county centroids
% the number of points placed in a county is proportional to its estimated gambling loss
% K-Means clustering then gravitates the rehab centers toward the highest density of loss.
rng(42);
pts_lon = []; pts_lat = [];
N_samples = 30000;
total_loss = sum(est_loss);
for i = 1:length(county_names)
    n = max(1, round(N_samples * est_loss(i) / total_loss));
    pts_lon = [pts_lon; county_lon(i) + 0.35*randn(n,1)];
    pts_lat = [pts_lat; county_lat(i) + 0.25*randn(n,1)];
end

K = 10;
[~, centers] = kmeans([pts_lon, pts_lat], K, 'Replicates', 50);

fprintf('\n=== Recommended Rehabilitation Center Locations ===\n');
center_labels = {'A','B','C','D','E','F','G','H','I','J'};
for k = 1:K
    fprintf('Center %s: Lon = %.3f, Lat = %.3f\n', center_labels{k}, centers(k,1), centers(k,2));
end

%% Pastel region colors and dark center colors
region_cmap = [
    0.784 0.902 0.784;   % light green
    0.733 0.871 0.984;   % light blue
    1.000 0.878 0.698;   % light orange
    0.973 0.733 0.816;   % light pink
    0.882 0.745 0.906;   % light purple
    1.000 0.976 0.769;   % light yellow
    0.698 0.875 0.851;   % light teal
    1.000 0.800 0.737;   % light deep-orange
    0.863 0.933 0.784;   % light lime
    0.702 0.898 0.988;   % light cyan
];
center_cmap = [
    0.180 0.490 0.196;
    0.086 0.396 0.753;
    0.902 0.318 0.000;
    0.533 0.055 0.310;
    0.290 0.078 0.549;
    0.514 0.471 0.090;
    0.000 0.302 0.251;
    0.749 0.212 0.047;
    0.337 0.545 0.161;
    0.004 0.341 0.608;
];

%% Create Figure (light background) 
bg_color = [0.863 0.910 0.941];   % light steel blue
fig = figure('Position', [100 100 1050 900], 'Color', [0.961 0.961 0.941]);
ax = axes('Parent', fig);
ax.Color = bg_color;  % <-- key: set axes background, not black
hold on;

%% color Voronoi regions using a dense grid masked by the Nevada state lines
lon_vec = linspace(-121, -113, 600);
lat_vec = linspace(34.2, 42.5, 600);
[GLON, GLAT] = meshgrid(lon_vec, lat_vec);
grid_pts = [GLON(:), GLAT(:)];
% inpolygon() isolates grid points strictly inside Nevada borders
in_nv = inpolygon(grid_pts(:,1), grid_pts(:,2), boundary_lon', boundary_lat');
grid_in = grid_pts(in_nv, :);
% find nearest rehab center for every coordinate in Nevada
D = pdist2(grid_in, centers);
[~, assign] = min(D, [], 2);
% plot the colored regions
for k = 1:K
    pts_k = grid_in(assign == k, :);
    if ~isempty(pts_k)
        scatter(pts_k(:,1), pts_k(:,2), 2, region_cmap(k,:), 'filled', ...
            'MarkerFaceAlpha', 0.88, 'MarkerEdgeAlpha', 0);
    end
end

%% Voronoi boundary lines 
% add distant mirror points to force the boundary lines to extend to the edge of the state
far = 12;
mirror_pts = [];
for k = 1:K
    for dx = [-far, far, 0, 0, far, -far]
        for dy = [0, 0, far, -far, far, -far]
            mirror_pts = [mirror_pts; centers(k,1)+dx, centers(k,2)+dy];
        end
    end
end
% combine centers and mirror points into a single matrix
all_pts = [centers; mirror_pts];
[vx, vy] = voronoi(all_pts(:,1), all_pts(:,2));plot(vx, vy, '-', 'Color', [0.27 0.27 0.27 0.7], 'LineWidth', 1.0);

% mask out any Voronoi spillover outside of Nevada with the background color
outer_x = [-122, -122, -112, -112, -122];
outer_y = [34,    43,   43,   34,   34];
patch([outer_x, NaN, fliplr(boundary_lon)], ...
      [outer_y, NaN, fliplr(boundary_lat)], ...
      bg_color, 'EdgeColor', 'none', 'FaceAlpha', 1.0);

%% Draw solid Nevada border
plot(boundary_lon, boundary_lat, '-', 'Color', [0.1 0.1 0.1], 'LineWidth', 2.5);

%% Plot County Data (Size and color indicate magnitude of gambling loss)
loss_norm = (est_loss - min(est_loss)) / (max(est_loss) - min(est_loss));
bubble_sizes = 25 + 550 * loss_norm.^0.35;
scatter(county_lon, county_lat, bubble_sizes, log10(est_loss), ...
    'filled', 'MarkerEdgeColor', [0.13 0.13 0.13], 'LineWidth', 0.9);
colormap(ax, hot);
cb = colorbar(ax, 'Location', 'eastoutside');
cb.Label.String = 'log_{10}(Est. Annual Gambling Loss, USD)';
cb.Label.FontSize = 10;

%% County labels 
short_names = strrep(county_names, ' County', '');
for i = 1:length(county_names)
    text(county_lon(i), county_lat(i)+0.18, short_names{i}, ...
        'FontSize', 6.5, 'HorizontalAlignment', 'center', ...
        'Color', [0.08 0.08 0.08], 'BackgroundColor', [1 1 1 0.6]);
end

% plot optimal rehab center locations as stars
for k = 1:K
    scatter(centers(k,1), centers(k,2), 320, center_cmap(k,:), ...
        'p', 'filled', 'MarkerEdgeColor', 'k', 'LineWidth', 1.1);
    text(centers(k,1), centers(k,2)-0.30, ['Center ' center_labels{k}], ...
        'FontSize', 8, 'FontWeight', 'bold', 'HorizontalAlignment', 'center', ...
        'Color', center_cmap(k,:), 'BackgroundColor', [1 1 1 0.9], ...
        'EdgeColor', center_cmap(k,:), 'Margin', 2.2);
end

%% Axes Formatting
xlim([-121.3 -113.0]);
ylim([34.2 42.8]);
xlabel('Longitude', 'FontSize', 11);
ylabel('Latitude',  'FontSize', 11);
title({'Nevada Gambling Loss — 10 Optimal Rehabilitation Center Locations', ...
       '(Loss-Weighted Voronoi  |  Weight \propto Estimated Annual Gambling Loss per County)'}, ...
       'FontSize', 12.5, 'FontWeight', 'bold');
grid on;
ax.GridAlpha = 0.18; ax.GridColor = [0.47 0.47 0.47];
ax.GridLineStyle = '--';
box on;

% Clean Legend
h1 = scatter(nan, nan, 100, [0.6 0.6 0.6], 'o', 'filled', 'MarkerEdgeColor', [0.2 0.2 0.2]);
h2 = scatter(nan, nan, 280, [0.3 0.3 0.3], 'p', 'filled', 'MarkerEdgeColor', 'k');
h3 = plot(nan, nan, '-', 'Color', [0.4 0.4 0.4], 'LineWidth', 1.2);
legend([h1 h2 h3], {'County centroid (size \propto loss)', ...
    'Recommended rehab center (\bigstar)', 'Voronoi service boundary'}, ...
    'Location', 'southwest', 'FontSize', 8.5, 'Color', 'white');

hold off;

% save final map
print(fig, 'rehab_voronoi_10.png', '-dpng', '-r150');
fprintf('\nFigure saved as rehab_voronoi_10.png\n');

%% ================================================================
% SENSITIVITY ANALYSES (SA-1 & SA-2)
%  Two analyses that test the robustness of the 10-center placement:
%    SA-1: Loss Weighting Exponent  (how much Clark County dominates)
%    SA-2: Spatial Jitter Radius  (assumed spread of gamblers in a county)
% =================================================================

% ================================================================
% SHARED SENSITIVITY DATA (Prefixed with sa_)
% =================================================================

sa_county_names = {'Carson City','Churchill County','Clark County','Douglas County',...
    'Elko County','Esmeralda County','Eureka County','Humboldt County',...
    'Lander County','Lincoln County','Lyon County','Mineral County',...
    'Nye County','Pershing County','Storey County','Washoe County','White Pine County'};
% country centroids
sa_county_lon = [-119.767, -118.344, -115.118, -119.618, -115.352, -117.634, ...
              -116.005, -118.148, -117.032, -114.887, -119.168, -118.399, ...
              -116.884, -118.396, -119.527, -119.641, -114.898];
sa_county_lat = [39.164, 39.549, 36.215, 38.912, 41.142, 37.786, ...
              39.977, 41.409, 39.882, 37.659, 38.864, 38.514, ...
              38.050, 40.456, 39.389, 40.654, 39.426];
 % total county financial loss (from q1/q2) 
sa_est_loss = [8565589, 4153481, 373759436, 10385300, 9561424, 41259, ...
            224893, 3059932, 1087186, 696844, 10976930, 581380, ...
            7511417, 934401, 945291, 92723314, 1627607];
% nevada state boundary polygon
sa_boundary_lon = [-114.046555 -114.047134 -114.047728 -114.049893 -114.050154 -114.049862 -114.049834 -114.050091 -114.050120 -114.049903 -114.050423 -114.048473 -114.051109 -114.051670 -114.051785 -114.051728 -114.052472 -114.052689 -114.052718 -114.052685 -114.052701 -114.051927 -114.051927 -114.051800 -114.051800 -114.051974 -114.051974 -114.051822 -114.051749 -114.050600 -114.050583 -114.050578 -114.050562 -114.046488 -114.046403 -114.048515 -114.047106 -114.046838 -114.060302 -114.063021 -114.120193 -114.125796 -114.138202 -114.148774 -114.154130 -114.213690 -114.233289 -114.238799 -114.252651 -114.263146 -114.292663 -114.303614 -114.307235 -114.310857 -114.328777 -114.365835 -114.381446 -114.513256 -114.572031 -114.631716 -114.736165 -114.744857 -114.755618 -114.743576 -114.731296 -114.706130 -114.704211 -114.705611 -114.707710 -114.700308 -114.689407 -114.676707 -114.657506 -114.653406 -114.653806 -114.671147 -114.674981 -114.676733 -114.677643 -114.662125 -114.652005 -114.627137 -114.604314 -114.595931 -114.569238 -114.569569 -114.572747 -114.578524 -114.584300 -114.599120 -114.621956 -114.635469 -114.633544 -114.633013 -114.804249 -114.805030 -114.925381 -114.925480 -115.145813 -115.146788 -115.160068 -115.160599 -115.225273 -115.271342 -115.303743 -115.388866 -115.391535 -115.393996 -115.404537 -115.406079 -115.647202 -115.647683 -115.648029 -115.689302 -115.846080 -115.892975 -115.912858 -116.093601 -116.097216 -116.488233 -117.000895 -117.166187 -117.500909 -117.832726 -118.039849 -118.039798 -118.428581 -118.746598 -119.125982 -119.156863 -119.328498 -119.450623 -119.450612 -119.494022 -119.494183 -119.585437 -119.587066 -119.587679 -119.904315 -120.001014 -120.002461 -120.003402 -120.004504 -120.005746 -120.005743 -120.005414 -120.005413 -120.005320 -120.005318 -120.003117 -120.003116 -120.001319 -120.001319 -120.000502 -120.000607 -119.997291 -119.997175 -119.997234 -119.997124 -119.996183 -119.996182 -119.996155 -119.996155 -119.995926 -119.999231 -119.999232 -119.999358 -119.999866 -119.999168 -119.986678 -119.790087 -119.360177 -119.324182 -118.777228 -118.775869 -118.197189 -117.026222 -117.018294 -116.626770 -116.586937 -116.510452 -116.485823 -116.483094 -116.463528 -116.163931 -116.160833 -116.038602 -116.038570 -116.030754 -116.030758 -116.018960 -116.018945 -116.012219 -116.012212 -115.986880 -115.038256 -115.031783 -114.914187 -114.763825 -114.598267 -114.498259 -114.498243 -114.281854 -114.107428 -114.107259 -114.061763 -114.061774 -114.048257 -114.048246 -114.041723 -114.041107 -114.041152 -114.039882 -114.042145 -114.043803 -114.043831 -114.043505 -114.045281 -114.045577 -114.045518 -114.046555];
sa_boundary_lat = [40.116931 39.906037 39.542742 38.677365 38.572920 38.547764 38.543784 38.404673 38.404536 38.148601 37.999961 37.809861 37.756276 37.746958 37.746249 37.745997 37.604776 37.517859 37.517264 37.502513 37.492014 37.370734 37.370459 37.293548 37.293044 37.284511 37.283848 37.090976 37.088434 37.000396 36.843141 36.800173 36.656259 36.473449 36.371873 36.289598 36.250591 36.194069 36.189363 36.186942 36.102228 36.077531 36.041284 36.027310 36.023862 36.015613 36.014289 36.014561 36.020193 36.025937 36.051118 36.066456 36.076544 36.083787 36.105501 36.133722 36.141665 36.151217 36.151610 36.142306 36.104367 36.098693 36.087166 35.983721 35.945157 35.878712 35.851984 35.848884 35.811885 35.700387 35.651412 35.640989 35.618289 35.610789 35.599490 35.520641 35.510564 35.499063 35.489742 35.444241 35.429165 35.409504 35.353584 35.325234 35.183480 35.163053 35.138725 35.128750 35.124999 35.121050 35.094678 35.028266 35.015644 35.002085 35.139689 35.140284 35.237039 35.237054 35.413182 35.413662 35.424129 35.424313 35.475907 35.512660 35.538207 35.605171 35.607271 35.609344 35.617605 35.618613 35.808995 35.809358 35.809629 35.842003 35.963596 35.999967 36.015359 36.155805 36.158346 36.459097 36.847694 36.970862 37.220282 37.464929 37.615245 37.615273 37.895613 38.124926 38.393170 38.414743 38.534648 38.619965 38.619964 38.649734 38.649852 38.713212 38.714345 38.714734 38.933324 38.999574 39.067489 39.112687 39.165599 39.225210 39.228664 39.313345 39.313848 39.316350 39.316479 39.445045 39.445113 39.722416 39.722420 39.779956 39.780779 40.071803 40.077245 40.091591 40.126363 40.262461 40.263532 40.321250 40.321838 40.499901 40.865899 40.867454 40.873101 41.183974 41.994540 41.995842 41.997544 41.994384 41.994278 41.992671 41.992692 41.996995 42.000252 41.999358 41.997750 41.997370 41.997096 41.996861 41.996885 41.996547 41.997555 41.997508 41.997460 41.997413 41.997399 41.997383 41.997762 41.997722 41.998048 41.998035 41.998534 41.996025 41.996008 41.999909 41.999909 41.994511 41.994599 41.994636 41.994264 41.993965 41.993831 41.993939 41.993797 41.993814 41.993721 41.993720 41.850573 41.850595 41.741991 40.999926 40.759205 40.758666 40.726292 40.506586 40.495801 40.494474 40.116931];
%colors
sa_region_cmap = [
    0.784 0.902 0.784;   0.733 0.871 0.984;   1.000 0.878 0.698;
    0.973 0.733 0.816;   0.882 0.745 0.906;   1.000 0.976 0.769;
    0.698 0.875 0.851;   1.000 0.800 0.737;   0.863 0.933 0.784;
    0.702 0.898 0.988];
    
sa_center_cmap = [
    0.180 0.490 0.196;   0.086 0.396 0.753;   0.902 0.318 0.000;
    0.533 0.055 0.310;   0.290 0.078 0.549;   0.514 0.471 0.090;
    0.000 0.302 0.251;   0.749 0.212 0.047;   0.337 0.545 0.161;
    0.004 0.341 0.608];
    
sa_K = 10; % K-means cluster count (Number of Rehab centers)
sa_N_samples = 30000; %Total random points generated to from the "gravity" of the state
sa_bg_color = [1 1 1]; % white bg

%% ================================================================
%  SA-1: LOSS WEIGHTING EXPONENT  (\alpha)
%  place rehab centers linearly proportional to loss (alpha = 1.0). 
%  Clark County (Las Vegas) contains ~70% of the state's financial 
%  gambling loss,so it monopolizes the centers. 
%  
%  - Decreasing alpha (< 1) flattens distribution, giving 
%    more weight to rural counties 
%  - Increasing alpha (> 1) focuses on the largest outliers
% =================================================================
sa1_alpha_values = [0.25, 0.50, 1.00, 2.00];
sa1_n_alpha = length(sa1_alpha_values);

% pre-compute a dense Cartesian grid. This is used later to calculate the 
% nearest rehab center for every single square mile of Nevada
sa_lon_vec = linspace(-121, -113, 400);
sa_lat_vec = linspace(34.2, 42.5, 400);
[sa_GLON, sa_GLAT] = meshgrid(sa_lon_vec, sa_lat_vec);
sa_grid_pts = [sa_GLON(:), sa_GLAT(:)];
% use inpolygon to mask out grid points that fall outside Nevada's borders
sa_in_nv = inpolygon(sa_grid_pts(:,1), sa_grid_pts(:,2), sa_boundary_lon', sa_boundary_lat');
sa_grid_in = sa_grid_pts(sa_in_nv, :);

% Outer mask polygon
sa_outer_x = [-122, -122, -112, -112, -122];
sa_outer_y = [34,    43,   43,   34,   34];

% store centers + metrics for each alpha
sa1_centers = cell(sa1_n_alpha, 1);
sa1_wmd     = zeros(sa1_n_alpha, 1);   %weighted mean distance
sa1_clark_centers = zeros(sa1_n_alpha, 1); %centers monopolized by clark

fprintf('\n%s\n', repmat('=', 1, 65));
fprintf('SA-1: LOSS WEIGHTING EXPONENT SWEEP\n');
fprintf('%s\n', repmat('=', 1, 65));

sa1_fig = figure('Position', [50 50 1400 900], 'Color', [1 1 1]);
sgtitle({'SA-1: Sensitivity to Loss Weighting Exponent (\alpha)', ...
         'Weight_i = est\_loss_i^\alpha   |   K = 10 centers'}, ...
         'FontSize', 13, 'FontWeight', 'bold');
         
for ai = 1:sa1_n_alpha
    sa1_alpha = sa1_alpha_values(ai);
    rng(42); % set seed for reproducibility 
    % apply the exponent \alpha to shift the gravity of the k-means distribution
    sa1_weighted_loss = sa_est_loss .^ sa1_alpha;
    sa1_total_w = sum(sa1_weighted_loss);
    % distribute the 30,000 points across the 17 counties based on the new weights
    sa1_pts_lon = []; sa1_pts_lat = [];
    for i = 1:length(sa_county_names)
        n = max(1, round(sa_N_samples * sa1_weighted_loss(i) / sa1_total_w));
        % scatter points slightly around the county centroid to simulate population spread
        sa1_pts_lon = [sa1_pts_lon; sa_county_lon(i) + 0.35*randn(n,1)];
        sa1_pts_lat = [sa1_pts_lat; sa_county_lat(i) + 0.25*randn(n,1)];
    end
    % Lloyd's K-Means Algorithm
    % finds 10 geometric centroids that minimize the total distance to all points
    % 50 replicates to avoid getting stuck in local minima
    [~, sa1_curr_centers] = kmeans([sa1_pts_lon, sa1_pts_lat], sa_K, 'Replicates', 50, 'MaxIter', 500);
    sa1_centers{ai} = sa1_curr_centers;

    %WMD = \sum (CountyLossShare * DistanceToNearestCenter)
    % lower WMD means the centers are very efficient at reaching the most lost dollars
    sa1_loss_share = sa_est_loss / sum(sa_est_loss);
    sa1_dists = pdist2([sa_county_lon' sa_county_lat'], sa1_curr_centers);
    sa1_min_dist = min(sa1_dists, [], 2);
    sa1_wmd(ai) = sum(sa1_loss_share' .* sa1_min_dist);
    
    % checks how many centers are within 1-degree radius of Las Vegas
    sa1_clark_dist = sqrt((sa1_curr_centers(:,1) - sa_county_lon(3)).^2 + (sa1_curr_centers(:,2) - sa_county_lat(3)).^2);
    sa1_clark_centers(ai) = sum(sa1_clark_dist < 1.0);
    
    fprintf('alpha = %.2f  |  Weighted Mean Dist = %.3f deg  |  Centers near Clark = %d/10\n', ...
        sa1_alpha, sa1_wmd(ai), sa1_clark_centers(ai));
        
    % =========================================================
    % SUBPLOT: VORONOI SPATIAL MAP
    % =========================================================
    sa1_ax = subplot(2, sa1_n_alpha, ai); hold on;
    sa1_ax.Color = sa_bg_color;
    % color code the map grid based on which cluster center is closest
    sa1_D = pdist2(sa_grid_in, sa1_curr_centers);
    [~, sa1_assign] = min(sa1_D, [], 2);
    for k = 1:sa_K
        pts_k = sa_grid_in(sa1_assign == k, :);
        if ~isempty(pts_k)
            scatter(pts_k(:,1), pts_k(:,2), 1.5, sa_region_cmap(k,:), 'filled', 'MarkerFaceAlpha', 0.85, 'MarkerEdgeAlpha', 0);
        end
    end
    % apply the mask to hide grid points outside Nevada
    patch([sa_outer_x, NaN, fliplr(sa_boundary_lon)], [sa_outer_y, NaN, fliplr(sa_boundary_lat)], sa_bg_color, 'EdgeColor', 'none', 'FaceAlpha', 1.0);
    plot(sa_boundary_lon, sa_boundary_lat, '-', 'Color', [0.1 0.1 0.1], 'LineWidth', 1.8);
    % plot county bubbles (size and color intensity proportional to loss)
    sa1_loss_norm = (sa_est_loss - min(sa_est_loss)) / (max(sa_est_loss) - min(sa_est_loss));
    sa1_bubble_sizes = 15 + 300 * sa1_loss_norm.^0.35;
    scatter(sa_county_lon, sa_county_lat, sa1_bubble_sizes, log10(sa_est_loss), 'filled', 'MarkerEdgeColor', [0.2 0.2 0.2], 'LineWidth', 0.6);
    colormap(sa1_ax, hot);
    % overlay the 10 calculated rehab centers as stars
    for k = 1:sa_K
        scatter(sa1_curr_centers(k,1), sa1_curr_centers(k,2), 200, sa_center_cmap(k,:), 'p', 'filled', 'MarkerEdgeColor', 'k', 'LineWidth', 0.9);
    end
    %formatting
    xlim([-120.5 -113.5]); ylim([34.8 42.3]);
    title(sprintf('\\alpha = %.2f', sa1_alpha), 'FontSize', 11, 'FontWeight', 'bold');
    if ai == 1, ylabel('Latitude', 'FontSize', 9); end
    xlabel('Longitude', 'FontSize', 9);
    grid on; sa1_ax.GridAlpha = 0.15; sa1_ax.GridLineStyle = '--'; box on;
    hold off;
end
% =========================================================
% SUBPLOT: SA-1 SUMMARY BAR CHARTS
% =========================================================
sa1_ax_wmd = subplot(2, sa1_n_alpha, sa1_n_alpha + 1 : sa1_n_alpha + 2);
bar(categorical(compose("\\alpha=%.2f", sa1_alpha_values)), sa1_wmd, 'FaceColor', [0.204 0.596 0.859], 'EdgeColor', 'none');
ylabel('Weighted Mean Distance (deg)'); title('Access Efficiency (lower = better coverage of losses)', 'FontSize', 10);
grid on; sa1_ax_wmd.GridAlpha = 0.15;

sa1_ax_clark = subplot(2, sa1_n_alpha, sa1_n_alpha + 3 : sa1_n_alpha + 4);
bar(categorical(compose("\\alpha=%.2f", sa1_alpha_values)), sa1_clark_centers, 'FaceColor', [0.906 0.298 0.235], 'EdgeColor', 'none');
ylabel('# Centers within 1° of Clark'); title('Clark County Concentration (10 total centers)', 'FontSize', 10);
ylim([0 sa_K]); grid on; sa1_ax_clark.GridAlpha = 0.15;

print(sa1_fig, 'SA1_loss_exponent.png', '-dpng', '-r150');
fprintf('\nSA-1 figure saved: SA1_loss_exponent.png\n');

%% ================================================================
%  SA-2: SPATIAL JITTER RADIUS  (lon_sigma, lat_sigma)
% jitter points around county using centroid using a normal distribution
% (test spatial robustness)
% =================================================================
sa2_jitter_scales = [0.10, 0.25, 0.50, 0.75];
sa2_n_jitter = length(sa2_jitter_scales);

sa2_centers = cell(sa2_n_jitter, 1);
sa2_wmd     = zeros(sa2_n_jitter, 1);
sa2_max_shift = zeros(sa2_n_jitter, 1);  %tracks physical volatility of the centers

fprintf('\n%s\n', repmat('=', 1, 65));
fprintf('SA-2: SPATIAL JITTER RADIUS SWEEP\n');
fprintf('%s\n', repmat('=', 1, 65));

sa2_fig = figure('Position', [80 80 1400 900], 'Color', [1 1 1]);
sgtitle({'SA-2: Sensitivity to Spatial Jitter Radius (\sigma)', ...
         'lon\_\sigma = scale,  lat\_\sigma = 0.714 \times scale   |   K = 10 centers'}, ...
         'FontSize', 13, 'FontWeight', 'bold');
         
for ji = 1:sa2_n_jitter
    sa2_s = sa2_jitter_scales(ji);
    % aspect ratio
    sa2_lon_sigma = sa2_s;
    sa2_lat_sigma = sa2_s * 0.714;   
    rng(42);
    % generate spread point cloud
    sa2_total_loss = sum(sa_est_loss);
    sa2_pts_lon = []; sa2_pts_lat = [];
    for i = 1:length(sa_county_names)
        n = max(1, round(sa_N_samples * sa_est_loss(i) / sa2_total_loss));
        sa2_pts_lon = [sa2_pts_lon; sa_county_lon(i) + sa2_lon_sigma*randn(n,1)];
        sa2_pts_lat = [sa2_pts_lat; sa_county_lat(i) + sa2_lat_sigma*randn(n,1)];
    end
    % K-Means clustering
    [~, sa2_curr_centers] = kmeans([sa2_pts_lon, sa2_pts_lat], sa_K, 'Replicates', 50, 'MaxIter', 500);
    sa2_centers{ji} = sa2_curr_centers;
    % WMD
    sa2_loss_share = sa_est_loss / sum(sa_est_loss);
    sa2_dists = pdist2([sa_county_lon' sa_county_lat'], sa2_curr_centers);
    sa2_min_dist = min(sa2_dists, [], 2);
    sa2_wmd(ji) = sum(sa2_loss_share' .* sa2_min_dist);
    
    fprintf('sigma_lon = %.2f, sigma_lat = %.2f  |  WMD = %.3f deg\n', sa2_lon_sigma, sa2_lat_sigma, sa2_wmd(ji));
    
    % =========================================================
    % SUBPLOT: VORONOI SPATIAL MAP
    % =========================================================
    sa2_ax = subplot(2, sa2_n_jitter, ji); hold on;
    sa2_ax.Color = sa_bg_color;
    
    sa2_D = pdist2(sa_grid_in, sa2_curr_centers);
    [~, sa2_assign] = min(sa2_D, [], 2);
    for k = 1:sa_K
        pts_k = sa_grid_in(sa2_assign == k, :);
        if ~isempty(pts_k)
            scatter(pts_k(:,1), pts_k(:,2), 1.5, sa_region_cmap(k,:), 'filled', 'MarkerFaceAlpha', 0.85, 'MarkerEdgeAlpha', 0);
        end
    end
    
    patch([sa_outer_x, NaN, fliplr(sa_boundary_lon)], [sa_outer_y, NaN, fliplr(sa_boundary_lat)], sa_bg_color, 'EdgeColor', 'none', 'FaceAlpha', 1.0);
    plot(sa_boundary_lon, sa_boundary_lat, '-', 'Color', [0.1 0.1 0.1], 'LineWidth', 1.8);
    scatter(sa_county_lon, sa_county_lat, sa1_bubble_sizes, log10(sa_est_loss), 'filled', 'MarkerEdgeColor', [0.2 0.2 0.2], 'LineWidth', 0.6);
    colormap(sa2_ax, hot);
    
    for k = 1:sa_K
        scatter(sa2_curr_centers(k,1), sa2_curr_centers(k,2), 200, sa_center_cmap(k,:), 'p', 'filled', 'MarkerEdgeColor', 'k', 'LineWidth', 0.9);
    end
    
    xlim([-120.5 -113.5]); ylim([34.8 42.3]);
    title(sprintf('\\sigma_{lon} = %.2f,  \\sigma_{lat} = %.2f', sa2_lon_sigma, sa2_lat_sigma), 'FontSize', 10, 'FontWeight', 'bold');
    if ji == 1, ylabel('Latitude', 'FontSize', 9); end
    xlabel('Longitude', 'FontSize', 9);
    grid on; sa2_ax.GridAlpha = 0.15; sa2_ax.GridLineStyle = '--'; box on;
    hold off;
end

% calculate max center volatility 
% use scale=0.50 as baseline , calculate how far the worst-behaving center
% drifted away from its original baseline position
sa2_baseline_idx = 3;
sa2_baseline_centers = sa2_centers{sa2_baseline_idx};
for ji = 1:sa2_n_jitter
    % use pdist2 to match each baseline center to its nearest equivalent in the current run
    sa2_D_match = pdist2(sa2_baseline_centers, sa2_centers{ji});
    [sa2_min_d, ~] = min(sa2_D_match, [], 2);
    sa2_max_shift(ji) = max(sa2_min_d);% store maximum displacement
end

% =========================================================
% SUBPLOT: SA-2 SUMMARY BAR CHARTS
% =========================================================

sa2_ax_wmd = subplot(2, sa2_n_jitter, sa2_n_jitter + 1 : sa2_n_jitter + 2);
bar(categorical(compose("\\sigma=%.2f", sa2_jitter_scales)), sa2_wmd, 'FaceColor', [0.204 0.596 0.859], 'EdgeColor', 'none');
ylabel('Weighted Mean Distance (deg)'); title('Access Efficiency vs. Jitter Radius', 'FontSize', 10);
grid on; sa2_ax_wmd.GridAlpha = 0.15;

sa2_ax_shift = subplot(2, sa2_n_jitter, sa2_n_jitter + 3 : sa2_n_jitter + 4);
bar(categorical(compose("\\sigma=%.2f", sa2_jitter_scales)), sa2_max_shift, 'FaceColor', [0.180 0.490 0.196], 'EdgeColor', 'none');
ylabel('Max Center Shift (deg)'); title(sprintf('Placement Stability (shift vs. baseline \\sigma=%.2f)', sa2_jitter_scales(sa2_baseline_idx)), 'FontSize', 10);
grid on; sa2_ax_shift.GridAlpha = 0.15;

print(sa2_fig, 'SA2_jitter_radius.png', '-dpng', '-r150');
fprintf('\nSA-2 figure saved: SA2_jitter_radius.png\n');

%% ================================================================
%  COMBINED NUMERICAL SUMMARY TABLE
% =================================================================
fprintf('\n%s\n', repmat('=', 1, 70));
fprintf('COMBINED SENSITIVITY SUMMARY\n');
fprintf('%s\n', repmat('=', 1, 70));

fprintf('\n--- SA-1: Loss Weighting Exponent ---\n');
fprintf('%-10s | %-22s | %-22s | %-18s\n', 'alpha', 'Weighted Mean Dist', 'Centers near Clark', '% Change in WMD');
fprintf('%s\n', repmat('-', 1, 76));
base_wmd_sa1 = sa1_wmd(sa1_alpha_values == 1.00);
for ai = 1:sa1_n_alpha
    pct = (sa1_wmd(ai) - base_wmd_sa1) / base_wmd_sa1 * 100;
    if sa1_alpha_values(ai) == 1.00
        fprintf('%-10.2f | %-22.4f | %-22d | baseline\n', sa1_alpha_values(ai), sa1_wmd(ai), sa1_clark_centers(ai));
    else
        fprintf('%-10.2f | %-22.4f | %-22d | %+.1f%%\n', sa1_alpha_values(ai), sa1_wmd(ai), sa1_clark_centers(ai), pct);
    end
end

fprintf('\n--- SA-2: Spatial Jitter Radius ---\n');
fprintf('%-12s | %-22s | %-22s | %-18s\n', 'sigma_lon', 'Weighted Mean Dist', 'Max Center Shift', '% Change in WMD');
fprintf('%s\n', repmat('-', 1, 78));
base_wmd_sa2 = sa2_wmd(sa2_baseline_idx);
for ji = 1:sa2_n_jitter
    pct = (sa2_wmd(ji) - base_wmd_sa2) / base_wmd_sa2 * 100;
    if ji == sa2_baseline_idx
        fprintf('%-12.2f | %-22.4f | %-22.4f | baseline\n', sa2_jitter_scales(ji), sa2_wmd(ji), sa2_max_shift(ji));
    else
        fprintf('%-12.2f | %-22.4f | %-22.4f | %+.1f%%\n', sa2_jitter_scales(ji), sa2_wmd(ji), sa2_max_shift(ji), pct);
    end
end
fprintf('\n%s\n', repmat('=', 1, 70));
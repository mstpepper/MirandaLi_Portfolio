% ============================================================
% Nevada_Gambling_Simulation.m
%
% Combined Q1 + Q2: For each county in Nevada, this script:
%   1) Creates N_SIM random people with demographics drawn
%      proportionally from All_Data.csv (age, household size, race)
%      plus gender (50/50) and education (bachelor's+ probability
%      from EducationReport.xlsx).
%   2) Computes each person's disposable income after taxes,
%      SNAP, and necessary expenditures (Q1 logic).
%   3) Runs a 365-day Markov-chain gambling simulation for each
%      person (Q2 logic) to obtain their annual net gambling outcome.
%   4) Averages the per-person gambling net across simulations,
%      then multiplies by the county's adult population to estimate
%      total county gambling loss.
%
% Requirements (in same folder):
%   - All_Data.csv
%   - EducationReport.xlsx
%   - taxfoundation_state_2025.xlsx  (for tax calculation;
%     if unavailable, Nevada state tax defaults to $0)
% ============================================================

clear; clc;
rng(2026);

% ====================== CONFIGURATION ========================
N_SIM = 1000;              % number of simulated people per county
filing_status = "married_joint";
include_snap  = true;
USE_TAX_TABLE = false;     % set true if taxfoundation_state_2025.xlsx is present

% ====================== LOAD DATA ============================

% --- All_Data.csv ---
fprintf('Loading All_Data.csv...\n');
opts = detectImportOptions("All_Data.csv", 'Delimiter', ',');
opts.VariableNamingRule = 'preserve';
counties_all = readtable("All_Data.csv", opts);

% --- EducationReport.xlsx ---
fprintf('Loading EducationReport.xlsx...\n');
edu_tbl = readtable("EducationReport.xlsx", 'ReadVariableNames', false);
edu_tbl.Properties.VariableNames = {'State', 'BachelorsPlusFrac'};

% --- Tax table (optional) ---
T_tax = [];
if USE_TAX_TABLE
    fprintf('Loading taxfoundation_state_2025.xlsx...\n');
    T_tax = readtable("taxfoundation_state_2025.xlsx", "Sheet", "Sheet1", "PreserveVariableNames", true);
end

% ====================== FILTER TO NEVADA ======================
nv_mask = strcmp(strtrim(string(counties_all.State)), "Nevada");
nv_counties = counties_all(nv_mask, :);
n_counties = height(nv_counties);
fprintf('Found %d Nevada counties.\n\n', n_counties);

% --- Nevada bachelor's degree+ probability ---
nv_edu_mask = strcmpi(string(edu_tbl.State), "Nevada");
if any(nv_edu_mask)
    P_BACHELORS = edu_tbl.BachelorsPlusFrac(find(nv_edu_mask, 1));
else
    P_BACHELORS = 0.274;  % fallback
    fprintf('Warning: Nevada not found in EducationReport. Using default %.1f%%.\n', P_BACHELORS*100);
end
fprintf('Nevada bachelor''s degree+ probability: %.1f%%\n\n', P_BACHELORS*100);

% ====================== AGE BIN DEFINITIONS ===================
% Column headers in All_Data.csv are Age 22, 27, ..., 90.
% These represent population counts in age bins centered on those values.
% Bin midpoints (used as the "age" for each person):
age_bins = [22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 72, 77, 82, 90];
age_col_names = strcat("Age ", string(age_bins));

% Household size bins
hh_sizes = [1, 2, 3, 4];
hh_col_names = ["1 person household", "2 person household", ...
                "3 person household", "4 person household"];

% ====================== MARKOV CHAIN BASE RATES ================
ANNUAL_BASE.non_to_casual         = 0.04;
ANNUAL_BASE.casual_to_non         = 0.15;
ANNUAL_BASE.casual_to_problem     = 0.02;
ANNUAL_BASE.problem_to_recovered  = 0.25;
ANNUAL_BASE.recovered_to_problem  = 0.25;

% ====================== MAIN SIMULATION LOOP ===================
fprintf('%s\n', repmat('=', 1, 70));
fprintf('NEVADA COUNTY GAMBLING LOSS SIMULATION\n');
fprintf('  Simulating %d people per county across %d counties\n', N_SIM, n_counties);
fprintf('%s\n\n', repmat('=', 1, 70));

% Pre-allocate output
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

    % --- Race population counts ---
    pop_white = row.White;
    pop_black = row.Black;
    pop_asian = row.Asian;

    % --- Age distribution for this county ---
    age_counts = zeros(1, length(age_bins));
    for ai = 1:length(age_bins)
        age_counts(ai) = row.(age_col_names{ai});
    end
    age_probs = age_counts / sum(age_counts);

    % --- Household size distribution ---
    hh_counts = zeros(1, 4);
    for hi = 1:4
        hh_counts(hi) = row.(hh_col_names{hi});
    end
    hh_probs = hh_counts / sum(hh_counts);

    % --- Race weights for expenditure ---
    pop_race_total = pop_white + pop_black + pop_asian;
    if pop_race_total == 0
        w_white = 1.0; w_black = 0.0; w_asian = 0.0;
    else
        w_white = pop_white / pop_race_total;
        w_black = pop_black / pop_race_total;
        w_asian = pop_asian / pop_race_total;
    end

    % --- Simulate N_SIM people ---
    person_disp       = zeros(N_SIM, 1);
    person_net_gamble = zeros(N_SIM, 1);
    person_is_gambler = zeros(N_SIM, 1);

    for pi = 1:N_SIM

        % (a) Randomly sample age from county age distribution
        sampled_age = age_bins(weighted_choice(1:length(age_bins), age_probs));

        % (b) Randomly sample household size
        sampled_hh = hh_sizes(weighted_choice(1:4, hh_probs));

        % (c) Randomly sample gender (50/50)
        if rand() < 0.5
            gender = 'male';
        else
            gender = 'female';
        end

        % (d) Randomly sample education
        if rand() < P_BACHELORS
            education = 'bachelors_plus';
        else
            education = 'no_college';
        end

        % (e) Randomly sample race for expenditure (individual-level)
        race_roll = rand();
        if race_roll < w_black
            race_exp = expenditure_race_component("African American");
        elseif race_roll < w_black + w_asian
            race_exp = expenditure_race_component("Asian");
        else
            race_exp = expenditure_race_component("White/Other");
        end

        % ---- Q1: Compute Disposable Income ----
        % Federal tax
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

        % ---- Q2: Markov Chain Gambling Simulation ----
        % Map age to Q2 age group
        if sampled_age < 35
            age_group = '18-34';
        elseif sampled_age < 50
            age_group = '35-49';
        elseif sampled_age < 65
            age_group = '50-64';
        else
            age_group = '65+';
        end

        % Use disposable income after expenditure as the gambling budget
        % If negative or very low, person still enters the simulation
        % but will have very low wager sizes
        gambling_income = max(disp_after, 0);

        result = simulate_person(gender, age_group, education, ...
                                 gambling_income, pi + ci*10000, 365, ANNUAL_BASE);

        person_net_gamble(pi) = result.annual_net;
        person_is_gambler(pi) = result.days_gambling > 0;

    end  % end person loop

    % ---- County Summary ----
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


% ============================================================
% ========================= FUNCTIONS =========================
% ============================================================

% ----- Weighted random choice -----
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

% ----- Race expenditure component lookup -----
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

    expenditure_age            = -13670 + 3275*A - 31.9*A*A;
    expenditure_household_size = 40647 + 27346*log(HS);
    expenditure_income         = 27680 + 0.341*I;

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

% ----- Total taxes: federal + state -----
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

% ----- Demographic multipliers -----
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

% ----- Transition matrix -----
function p_daily = to_daily(p_annual)
    p_daily = 1.0 - (1.0 - p_annual)^(1.0 / 365.0);
end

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

% ----- Initial state distribution -----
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

% ----- Daily gambling outcome -----
function peak = is_sports_peak(day_of_year)
    peak = ~(day_of_year >= 182 && day_of_year <= 212);
end

function frac = sample_wager_fraction(state)
    switch state
        case 1, frac = 0.0; return;
        case 2, mean_f = 0.016; cv = 0.80;
        case 3, mean_f = 0.043; cv = 1.00;
        case 4, frac = 0.0; return;
        otherwise, frac = 0.0; return;
    end
    sigma2 = log(1 + cv^2);
    mu = log(mean_f) - sigma2 / 2;
    frac = exp(mu + sqrt(sigma2) * randn());
    frac = min(frac, 0.60);
end

function n_bets = sample_bets_per_session(state)
    if state == 2
        n_bets = randi([1, 3]);
    elseif state == 3
        PROBLEM_BETS_MU    = 1.39;
        PROBLEM_BETS_SIGMA = 0.60;
        n = exp(PROBLEM_BETS_MU + PROBLEM_BETS_SIGMA * randn());
        n_bets = round(min(max(n, 1), 30));
    else
        n_bets = 0;
    end
end

function outcome = daily_net_outcome(state, monthly_disposable_income, day_of_year)
    HOUSE_EDGE = 0.10;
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
    if rand() > base_freq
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
        win_prob = 0.5 - 0.15 / 2;
    end
    per_bet = session_wager / n_bets;
    wins = rand(1, n_bets) < win_prob;
    outcomes = zeros(1, n_bets);
    outcomes(wins)  =  per_bet;
    outcomes(~wins) = -per_bet;
    outcome = sum(outcomes);
end

% ----- Full person simulation (365-day Markov chain) -----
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
        if state == 2 && cumulative_loss < -entertainment_budget
            state = 1;
        else
            state = weighted_choice(1:4, T(state, :));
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